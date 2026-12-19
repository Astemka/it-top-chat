#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>

namespace ittop::net {

inline sockaddr_in make_sockaddr(uint16_t port, const std::string &ip = "") {
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  if (ip.empty()) {
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
  } else if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {
    throw std::invalid_argument("Некорректный IP: " + ip);
  }
  return addr;
}

inline std::string sockaddr_to_ip(const sockaddr_in &addr) {
  char buf[INET_ADDRSTRLEN]{};
  ::inet_ntop(AF_INET, &addr.sin_addr, buf, sizeof(buf));
  return std::string(buf);
}

[[noreturn]] inline void throw_socket_error(const std::string &what) {
  throw std::system_error(errno, std::generic_category(), what);
}

} // namespace ittop::net
