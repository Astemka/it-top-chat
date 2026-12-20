#include "ittop/net/tcp_server.hpp"

namespace ittop::net {

TcpServer::~TcpServer() { close(); }

TcpServer::TcpServer(TcpServer &&other) noexcept
    : fd_(other.fd_), accept_timeout_(other.accept_timeout_) {
  other.fd_ = -1;
}

TcpServer &TcpServer::operator=(TcpServer &&other) noexcept {
  if (this != &other) {
    close();
    fd_ = other.fd_;
    accept_timeout_ = other.accept_timeout_;
    other.fd_ = -1;
  }
  return *this;
}

void TcpServer::close() noexcept {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

void TcpServer::open() {
  if (is_open())
    return;

  fd_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (fd_ < 0) {
    throw_socket_error("TcpServer::open");
  }
}

void TcpServer::set_reuse_addr(bool enable) {
  int value = enable ? 1 : 0;
  if (::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &value, sizeof(value)) != 0) {
    throw_socket_error("TcpServer::set_reuse_addr");
  }
}

void TcpServer::bind(uint16_t port) {
  sockaddr_in addr = make_sockaddr(port);
  if (::bind(fd_, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) !=
      0) {
    throw_socket_error("TcpServer::bind");
  }
}

void TcpServer::listen(int backlog) {
  if (::listen(fd_, backlog) != 0) {
    throw_socket_error("TcpServer::listen");
  }
}

void TcpServer::set_accept_timeout(std::chrono::milliseconds timeout) {
  accept_timeout_ = timeout;
}

std::optional<TcpClient> TcpServer::accept() {
  fd_set rfds;
  FD_ZERO(&rfds);
  FD_SET(fd_, &rfds);

  timeval tv{};
  tv.tv_sec = static_cast<long>(accept_timeout_.count() / 1000);
  tv.tv_usec = static_cast<long>((accept_timeout_.count() % 1000) * 1000);

  int sel = ::select(fd_ + 1, &rfds, nullptr, nullptr, &tv);
  if (sel <= 0) {
    return std::nullopt;
  }

  sockaddr_in from{};
  socklen_t from_len = sizeof(from);
  int client_fd = ::accept(fd_, reinterpret_cast<sockaddr *>(&from), &from_len);
  if (client_fd < 0) {
    return std::nullopt;
  }

  return TcpClient(client_fd);
}

} // namespace ittop::net
