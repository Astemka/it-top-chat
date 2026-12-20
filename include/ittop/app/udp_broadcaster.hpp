#pragma once

#include "ittop/net/udp_socket.hpp"

#include <atomic>
#include <string>
#include <thread>

namespace ittop::app {

class UdpBroadcaster {
public:
  UdpBroadcaster(net::UdpSocket &sock, std::string sender_id,
                 std::string nickname, std::string broadcast_addr,
                 std::atomic<bool> &running);

  ~UdpBroadcaster();

  UdpBroadcaster(const UdpBroadcaster &) = delete;
  UdpBroadcaster &operator=(const UdpBroadcaster &) = delete;

  void start();
  void stop();
  void join();

private:
  void run();

  net::UdpSocket &sock_;
  std::string sender_id_;
  std::string nickname_;
  std::string broadcast_addr_;
  std::atomic<bool> &running_;
  std::thread thread_;
};

} // namespace ittop::app
