#include "ittop/net/tcp_client.hpp"

#include <fcntl.h>

namespace ittop::net {

TcpClient::~TcpClient() { close(); }

TcpClient::TcpClient(TcpClient &&other) noexcept : fd_(other.fd_) {
  other.fd_ = -1;
}

TcpClient &TcpClient::operator=(TcpClient &&other) noexcept {
  if (this != &other) {
    close();
    fd_ = other.fd_;
    other.fd_ = -1;
  }
  return *this;
}

void TcpClient::close() noexcept {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

void TcpClient::open() {
  if (is_open())
    return;

  fd_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (fd_ < 0) {
    throw_socket_error("TcpClient::open");
  }
}

bool TcpClient::connect(const std::string &ip, uint16_t port,
                        std::chrono::milliseconds timeout) {
  sockaddr_in addr = make_sockaddr(port, ip);

  int flags = ::fcntl(fd_, F_GETFL, 0);
  if (flags < 0) {
    return false;
  }
  if (::fcntl(fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
    return false;
  }

  int rc =
      ::connect(fd_, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr));
  if (rc == 0) {
    ::fcntl(fd_, F_SETFL, flags);
    return true;
  }
  if (errno != EINPROGRESS) {
    ::fcntl(fd_, F_SETFL, flags);
    return false;
  }

  fd_set wfds;
  FD_ZERO(&wfds);
  FD_SET(fd_, &wfds);

  timeval tv{};
  tv.tv_sec = static_cast<long>(timeout.count() / 1000);
  tv.tv_usec = static_cast<long>((timeout.count() % 1000) * 1000);

  int sel = ::select(fd_ + 1, nullptr, &wfds, nullptr, &tv);
  ::fcntl(fd_, F_SETFL, flags);

  if (sel <= 0) {
    return false;
  }

  int so_error = 0;
  socklen_t len = sizeof(so_error);
  if (::getsockopt(fd_, SOL_SOCKET, SO_ERROR, &so_error, &len) < 0) {
    return false;
  }
  return so_error == 0;
}

void TcpClient::set_receive_timeout(std::chrono::milliseconds timeout) {
  timeval tv{};
  tv.tv_sec = static_cast<long>(timeout.count() / 1000);
  tv.tv_usec = static_cast<long>((timeout.count() % 1000) * 1000);

  if (::setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) != 0) {
    throw_socket_error("TcpClient::set_receive_timeout");
  }
}

void TcpClient::send_all(const std::string &data) {
  std::size_t sent = 0;
  while (sent < data.size()) {
    auto n = ::send(fd_, data.data() + sent, data.size() - sent, 0);
    if (n <= 0) {
      throw_socket_error("TcpClient::send_all");
    }
    sent += static_cast<std::size_t>(n);
  }
}

std::optional<std::string> TcpClient::recv_line() {
  std::string line;
  char c;
  while (true) {
    auto n = ::recv(fd_, &c, 1, 0);
    if (n <= 0) {
      return std::nullopt;
    }
    if (c == '\n') {
      return line;
    }
    line.push_back(c);
  }
}

} // namespace ittop::net
