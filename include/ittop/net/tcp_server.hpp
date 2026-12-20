#pragma once

#include "ittop/net/tcp_client.hpp"

namespace ittop::net {

class TcpServer {
public:
  TcpServer() = default;
  ~TcpServer();

  TcpServer(const TcpServer &) = delete;
  TcpServer &operator=(const TcpServer &) = delete;

  TcpServer(TcpServer &&other) noexcept;
  TcpServer &operator=(TcpServer &&other) noexcept;

  bool is_open() const noexcept { return fd_ >= 0; }
  void close() noexcept;

  void open();
  void set_reuse_addr(bool enable);
  void bind(uint16_t port);
  void listen(int backlog = 8);
  void set_accept_timeout(std::chrono::milliseconds timeout);

  std::optional<TcpClient> accept();

private:
  int fd_ = -1;
  std::chrono::milliseconds accept_timeout_{500};
};

} // namespace ittop::net
