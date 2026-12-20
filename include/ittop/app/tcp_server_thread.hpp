#pragma once

#include "ittop/net/tcp_server.hpp"

#include <atomic>
#include <mutex>
#include <string>
#include <thread>

namespace ittop::app {

class TcpServerThread {
public:
  TcpServerThread(net::TcpServer &srv, std::string own_sender_id,
                  std::string own_nickname, std::atomic<bool> &running,
                  std::mutex &console_mutex);

  ~TcpServerThread();

  TcpServerThread(const TcpServerThread &) = delete;
  TcpServerThread &operator=(const TcpServerThread &) = delete;

  void start();
  void stop();
  void join();

private:
  void run();

  net::TcpServer &srv_;
  std::string own_sender_id_;
  std::string own_nickname_;
  std::atomic<bool> &running_;
  std::mutex &console_mutex_;
  std::thread thread_;
};

} // namespace ittop::app
