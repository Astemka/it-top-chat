#pragma once

#include "ittop/net/net_common.hpp"

namespace ittop::net {

class TcpClient {
public:
  TcpClient() = default;
  ~TcpClient();

  TcpClient(const TcpClient &) = delete;
  TcpClient &operator=(const TcpClient &) = delete;

  TcpClient(TcpClient &&other) noexcept;
  TcpClient &operator=(TcpClient &&other) noexcept;

  bool is_open() const noexcept { return fd_ >= 0; }
  void close() noexcept;

  void open();

  bool connect(const std::string &ip, uint16_t port,
               std::chrono::milliseconds timeout);

  void set_receive_timeout(std::chrono::milliseconds timeout);

  void send_all(const std::string &data);
  std::optional<std::string> recv_line();

private:
  friend class TcpServer;
  explicit TcpClient(int fd) noexcept : fd_(fd) {}

  int fd_ = -1;
};

} // namespace ittop::net
