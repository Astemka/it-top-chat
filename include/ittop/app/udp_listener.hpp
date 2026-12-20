#pragma once

#include "ittop/net/udp_socket.hpp"
#include "ittop/peer_manager.hpp"

#include <atomic>
#include <string>
#include <thread>

namespace ittop::app {

class UdpListener {
public:
  UdpListener(net::UdpSocket &sock, PeerManager &peers,
              std::string own_sender_id, std::atomic<bool> &running);

  ~UdpListener();

  UdpListener(const UdpListener &) = delete;
  UdpListener &operator=(const UdpListener &) = delete;

  void start();
  void stop();
  void join();

private:
  void run();

  net::UdpSocket &sock_;
  PeerManager &peers_;
  std::string own_sender_id_;
  std::atomic<bool> &running_;
  std::thread thread_;
};

} // namespace ittop::app
