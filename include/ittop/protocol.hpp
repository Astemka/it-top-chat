#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace ittop {

inline constexpr const char *kSignature = "ITTOP";
inline constexpr const char *kVersion = "1";
inline constexpr uint16_t kUdpPort = 49500;
inline constexpr uint16_t kTcpPort = 49500;
inline constexpr char kDelimiter = '|';
inline constexpr auto kBroadcastInterval = std::chrono::seconds(3);
inline constexpr auto kPeerTimeout = std::chrono::seconds(10);
inline constexpr const char *kBroadcastAddress = "255.255.255.255";

enum class PacketType { HELLO, BYE, MSG, ACK };

struct Packet {
  std::string type;
  std::string sender_id;
  std::string nickname;
  std::string payload;
};

std::string type_to_string(PacketType t);
std::string to_string(const Packet &p);
std::optional<Packet> parse(const std::string &raw);

} // namespace ittop
