#include "ittop/protocol.hpp"

#include <vector>

namespace ittop {

std::string type_to_string(PacketType t) {
  switch (t) {
  case PacketType::HELLO:
    return "HELLO";
  case PacketType::BYE:
    return "BYE";
  case PacketType::MSG:
    return "MSG";
  case PacketType::ACK:
    return "ACK";
  }
  return "";
}

std::string to_string(const Packet &p) {
  std::string out;
  out.reserve(64);
  out += kSignature;
  out += kDelimiter;
  out += kVersion;
  out += kDelimiter;
  out += p.type;
  out += kDelimiter;
  out += p.sender_id;
  out += kDelimiter;
  out += p.nickname;
  out += kDelimiter;
  out += p.payload;
  return out;
}

static std::vector<std::string> split(const std::string &s, char delim) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (true) {
    auto pos = s.find(delim, start);
    if (pos == std::string::npos) {
      parts.push_back(s.substr(start));
      break;
    }
    parts.push_back(s.substr(start, pos - start));
    start = pos + 1;
  }
  return parts;
}

std::optional<Packet> parse(const std::string &raw) {
  std::string s = raw;

  while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) {
    s.pop_back();
  }

  if (s.find('\n') != std::string::npos) {
    return std::nullopt;
  }

  auto parts = split(s, kDelimiter);
  if (parts.size() != 6)
    return std::nullopt;
  if (parts[0] != kSignature)
    return std::nullopt;
  if (parts[1] != kVersion)
    return std::nullopt;

  const std::string &type = parts[2];
  if (type != "HELLO" && type != "BYE" && type != "MSG" && type != "ACK") {
    return std::nullopt;
  }

  Packet p;
  p.type = parts[2];
  p.sender_id = parts[3];
  p.nickname = parts[4];
  p.payload = parts[5];
  return p;
}

} // namespace ittop
