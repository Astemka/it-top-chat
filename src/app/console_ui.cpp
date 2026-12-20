#include "ittop/app/console_ui.hpp"
#include "ittop/net/tcp_client.hpp"
#include "ittop/protocol.hpp"

#include <chrono>
#include <iostream>
#include <sstream>

namespace ittop::app {

ConsoleUI::ConsoleUI(PeerManager &peers, std::string own_sender_id,
                     std::string own_nickname, std::atomic<bool> &running,
                     std::mutex &console_mutex)
    : peers_(peers), own_sender_id_(std::move(own_sender_id)),
      own_nickname_(std::move(own_nickname)), running_(running),
      console_mutex_(console_mutex) {}

void ConsoleUI::run() {
  std::string line;

  while (running_.load()) {
    {
      std::lock_guard<std::mutex> lk(console_mutex_);
      std::cout << "> " << std::flush;
    }

    if (!std::getline(std::cin, line)) {
      cmd_exit();
      break;
    }

    if (line.empty()) {
      continue;
    }

    if (line == "/exit") {
      cmd_exit();
      break;
    }

    if (line == "/list") {
      cmd_list();
      continue;
    }

    if (line.rfind("/msg ", 0) == 0) {
      std::istringstream iss(line);
      std::string cmd;
      std::string target_id;
      iss >> cmd >> target_id;

      std::string text;
      std::getline(iss, text);
      if (!text.empty() && text[0] == ' ') {
        text.erase(0, 1);
      }

      if (target_id.empty() || text.empty()) {
        std::lock_guard<std::mutex> lk(console_mutex_);
        std::cout << "Использование: /msg <ID> <текст>\n";
      } else {
        cmd_msg(target_id, text);
      }
      continue;
    }

    std::lock_guard<std::mutex> lk(console_mutex_);
    std::cout << "Команды: /list | /msg <ID> <текст> | /exit\n";
  }
}

void ConsoleUI::cmd_list() {
  auto peers = peers_.snapshot();

  std::lock_guard<std::mutex> lk(console_mutex_);

  if (peers.empty()) {
    std::cout << "Никого в сети.\n";
    return;
  }

  std::cout << "Онлайн (" << peers.size() << "):\n";
  for (const auto &p : peers) {
    std::cout << "  " << p.sender_id << "  " << p.nickname << "  " << p.ip
              << "\n";
  }
}

void ConsoleUI::cmd_msg(const std::string &target_id, const std::string &text) {
  auto peer = peers_.find(target_id);
  if (!peer) {
    std::lock_guard<std::mutex> lk(console_mutex_);
    std::cout << "Пир " << target_id << " не найден\n";
    return;
  }

  try {
    net::TcpClient client;
    client.open();

    if (!client.connect(peer->ip, kTcpPort, std::chrono::milliseconds(3000))) {
      std::lock_guard<std::mutex> lk(console_mutex_);
      std::cout << "Не удалось подключиться к " << peer->ip << "\n";
      return;
    }

    client.set_receive_timeout(std::chrono::milliseconds(3000));

    Packet msg;
    msg.type = type_to_string(PacketType::MSG);
    msg.sender_id = own_sender_id_;
    msg.nickname = own_nickname_;
    msg.payload = text;

    client.send_all(to_string(msg) + "\n");

    auto ack_line = client.recv_line();

    std::lock_guard<std::mutex> lk(console_mutex_);
    if (ack_line) {
      std::cout << "Отправлено. ACK: " << *ack_line << "\n";
    } else {
      std::cout << "Отправлено, но ACK не получен\n";
    }
  } catch (const std::exception &e) {
    std::lock_guard<std::mutex> lk(console_mutex_);
    std::cout << "Ошибка: " << e.what() << "\n";
  }
}

void ConsoleUI::cmd_exit() { running_ = false; }

} // namespace ittop::app
