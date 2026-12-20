#include "ittop/app/console_ui.hpp"
#include "ittop/app/tcp_server_thread.hpp"
#include "ittop/app/udp_broadcaster.hpp"
#include "ittop/app/udp_listener.hpp"
#include "ittop/net/tcp_server.hpp"
#include "ittop/net/udp_socket.hpp"
#include "ittop/peer_manager.hpp"
#include "ittop/protocol.hpp"

#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <string>

int main(int argc, char **argv) {
  using namespace std::chrono_literals;

  if (argc < 3) {
    std::cerr << "Использование: " << argv[0]
              << " <SENDER_ID> <NICKNAME> [BROADCAST_ADDR]\n";
    return 1;
  }

  std::string sender_id = argv[1];
  std::string nickname = argv[2];
  std::string broadcast = (argc >= 4) ? argv[3] : ittop::kBroadcastAddress;

  if (nickname.find(ittop::kDelimiter) != std::string::npos) {
    std::cerr << "NICKNAME не должен содержать '|'\n";
    return 1;
  }

  try {
    ittop::net::UdpSocket udp;
    udp.open();
    udp.set_broadcast(true);
    udp.set_reuse_addr(true);
    udp.set_receive_timeout(200ms);
    udp.bind(ittop::kUdpPort);

    ittop::net::TcpServer tcp;
    tcp.open();
    tcp.set_reuse_addr(true);
    tcp.bind(ittop::kTcpPort);
    tcp.listen(8);
    tcp.set_accept_timeout(500ms);

    ittop::PeerManager peers;
    std::atomic<bool> running{true};
    std::mutex console_mutex;

    ittop::app::UdpBroadcaster broadcaster(udp, sender_id, nickname, broadcast,
                                           running);
    ittop::app::UdpListener listener(udp, peers, sender_id, running);
    ittop::app::TcpServerThread tcp_thread(tcp, sender_id, nickname, running,
                                           console_mutex);

    broadcaster.start();
    listener.start();
    tcp_thread.start();

    std::cout << "Запущено. ID=" << sender_id << " nickname=" << nickname
              << " broadcast=" << broadcast << "\n"
              << "Команды: /list | /msg <ID> <текст> | /exit\n";

    ittop::app::ConsoleUI ui(peers, sender_id, nickname, running,
                             console_mutex);
    ui.run();

    running = false;
    broadcaster.stop();
    broadcaster.join();
    listener.stop();
    listener.join();
    tcp_thread.stop();
    tcp_thread.join();

  } catch (const std::exception &e) {
    std::cerr << "Ошибка: " << e.what() << "\n";
    return 1;
  }

  return 0;
}
