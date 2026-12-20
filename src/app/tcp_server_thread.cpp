#include "ittop/app/tcp_server_thread.hpp"
#include "ittop/protocol.hpp"

#include <chrono>
#include <iostream>

namespace ittop::app {

TcpServerThread::TcpServerThread(net::TcpServer &srv, std::string own_sender_id,
                                 std::string own_nickname,
                                 std::atomic<bool> &running,
                                 std::mutex &console_mutex)
    : srv_(srv), own_sender_id_(std::move(own_sender_id)),
      own_nickname_(std::move(own_nickname)), running_(running),
      console_mutex_(console_mutex) {}

TcpServerThread::~TcpServerThread() {
  stop();
  join();
}

void TcpServerThread::start() {
  thread_ = std::thread(&TcpServerThread::run, this);
}

void TcpServerThread::stop() { running_ = false; }

void TcpServerThread::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void TcpServerThread::run() {
  using namespace std::chrono_literals;

  while (running_.load()) {
    auto accepted = srv_.accept();
    if (!accepted) {
      continue;
    }

    net::TcpClient &client = *accepted;
    client.set_receive_timeout(5s);

    auto line = client.recv_line();
    if (!line) {
      continue;
    }

    auto pkt = parse(*line);
    if (!pkt) {
      continue;
    }
    if (pkt->type != "MSG") {
      continue;
    }

    {
      std::lock_guard<std::mutex> lk(console_mutex_);
      std::cout << "\n[MSG] " << pkt->nickname << " (" << pkt->sender_id
                << "): " << pkt->payload << "\n> " << std::flush;
    }

    Packet ack;
    ack.type = type_to_string(PacketType::ACK);
    ack.sender_id = own_sender_id_;
    ack.nickname = own_nickname_;
    ack.payload = "";

    try {
      client.send_all(to_string(ack) + "\n");
    } catch (const std::exception &) {
    }
  }
}

} // namespace ittop::app
