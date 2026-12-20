#include "ittop/net/tcp_server.hpp"
#include <chrono>
#include <iostream>
#include <thread>

int main() {
  ittop::net::TcpServer srv;
  srv.open();
  srv.set_reuse_addr(true);
  srv.bind(49500);
  srv.listen();
  srv.set_accept_timeout(std::chrono::milliseconds(3000));

  std::thread client_thread([]() {
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    ittop::net::TcpClient c;
    c.open();
    if (c.connect("127.0.0.1", 49500, std::chrono::milliseconds(1000))) {
      c.send_all("hello\n");
    }
  });

  if (auto accepted = srv.accept()) {
    accepted->set_receive_timeout(std::chrono::milliseconds(1000));
    auto line = accepted->recv_line();
    std::cout << "accepted, line: " << (line ? *line : std::string("<none>"))
              << "\n";
  } else {
    std::cout << "timeout\n";
  }

  client_thread.join();
  return 0;
}
