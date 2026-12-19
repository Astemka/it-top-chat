#include "ittop/net/udp_socket.hpp"

#include <stdexcept>
#include <vector>

namespace ittop::net {

UdpSocket::~UdpSocket() { close(); }

UdpSocket::UdpSocket(UdpSocket &&other) noexcept : fd_(other.fd_) {
  other.fd_ = -1;
}

UdpSocket &UdpSocket::operator=(UdpSocket &&other) noexcept {
  if (this != &other) {
    close();
    fd_ = other.fd_;
    other.fd_ = -1;
  }
  return *this;
}

void UdpSocket::close() noexcept {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

void UdpSocket::open() {
  if (is_open())
    return;

  fd_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (fd_ < 0) {
    throw_socket_error("UdpSocket::open");
  }
}

void UdpSocket::set_broadcast(bool enable) {
  int value = enable ? 1 : 0;
  if (::setsockopt(fd_, SOL_SOCKET, SO_BROADCAST, &value, sizeof(value)) != 0) {
    throw_socket_error("UdpSocket::set_broadcast");
  }
}

void UdpSocket::set_reuse_addr(bool enable) {
  int value = enable ? 1 : 0;
  if (::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &value, sizeof(value)) != 0) {
    throw_socket_error("UdpSocket::set_reuse_addr");
  }
}

void UdpSocket::bind(uint16_t port) {
  sockaddr_in addr = make_sockaddr(port);
  if (::bind(fd_, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) !=
      0) {
    throw_socket_error("UdpSocket::bind");
  }
}

void UdpSocket::set_receive_timeout(std::chrono::milliseconds timeout) {
  timeval tv{};
  tv.tv_sec = static_cast<long>(timeout.count() / 1000);
  tv.tv_usec = static_cast<long>((timeout.count() % 1000) * 1000);

  if (::setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) != 0) {
    throw_socket_error("UdpSocket::set_receive_timeout");
  }
}

void UdpSocket::send_to(const std::string &data, const std::string &ip,
                        uint16_t port) {
  sockaddr_in addr = make_sockaddr(port, ip);

  auto sent = ::sendto(fd_, data.data(), data.size(), 0,
                       reinterpret_cast<const sockaddr *>(&addr), sizeof(addr));
  if (sent < 0) {
    throw_socket_error("UdpSocket::send_to");
  }
}

std::optional<RecvResult> UdpSocket::recv_from(std::size_t max_bytes) {
  std::vector<char> buffer(max_bytes);
  sockaddr_in from{};
  socklen_t from_len = sizeof(from);

  auto n = ::recvfrom(fd_, buffer.data(), buffer.size(), 0,
                      reinterpret_cast<sockaddr *>(&from), &from_len);

  if (n < 0) {
    return std::nullopt;
  }

  RecvResult result;
  result.data.assign(buffer.data(), static_cast<std::size_t>(n));
  result.sender_ip = sockaddr_to_ip(from);
  return result;
}

} // namespace ittop::net
