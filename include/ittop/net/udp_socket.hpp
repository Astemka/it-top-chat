#pragma once

#include "ittop/net/net_common.hpp"

namespace ittop::net {

struct RecvResult {
  std::string data;
  std::string sender_ip;
};

class UdpSocket {
public:
  UdpSocket() = default;
  ~UdpSocket();

  UdpSocket(const UdpSocket &) = delete;
  UdpSocket &operator=(const UdpSocket &) = delete;

  UdpSocket(UdpSocket &&other) noexcept;
  UdpSocket &operator=(UdpSocket &&other) noexcept;

  bool is_open() const noexcept { return fd_ >= 0; }
  void close() noexcept;

  void open();
  void set_broadcast(bool enable);
  void set_reuse_addr(bool enable);
  void bind(uint16_t port);
  void set_receive_timeout(std::chrono::milliseconds timeout);

  void send_to(const std::string &data, const std::string &ip, uint16_t port);
  std::optional<RecvResult> recv_from(std::size_t max_bytes);

private:
  int fd_ = -1;
};

} // namespace ittop::net
