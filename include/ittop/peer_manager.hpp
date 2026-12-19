#pragma once

#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace ittop {

struct PeerInfo {
  std::string sender_id;
  std::string nickname;
  std::string ip;
  std::chrono::steady_clock::time_point last_seen;
};

class PeerManager {
public:
  void update(const PeerInfo &info);
  void remove(const std::string &sender_id);
  std::vector<PeerInfo> snapshot() const;
  std::optional<PeerInfo> find(const std::string &sender_id) const;
  void purge_stale(std::chrono::seconds timeout);

private:
  mutable std::mutex mutex_;
  std::unordered_map<std::string, PeerInfo> peers_;
};

} // namespace ittop
