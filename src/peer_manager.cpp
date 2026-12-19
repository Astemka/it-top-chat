#include "ittop/peer_manager.hpp"

namespace ittop {

void PeerManager::update(const PeerInfo &info) {
  std::lock_guard<std::mutex> lk(mutex_);
  peers_[info.sender_id] = info;
}

void PeerManager::remove(const std::string &sender_id) {
  std::lock_guard<std::mutex> lk(mutex_);
  peers_.erase(sender_id);
}

std::vector<PeerInfo> PeerManager::snapshot() const {
  std::lock_guard<std::mutex> lk(mutex_);
  std::vector<PeerInfo> out;
  out.reserve(peers_.size());
  for (const auto &entry : peers_) {
    out.push_back(entry.second);
  }
  return out;
}

std::optional<PeerInfo> PeerManager::find(const std::string &sender_id) const {
  std::lock_guard<std::mutex> lk(mutex_);
  auto it = peers_.find(sender_id);
  if (it == peers_.end()) {
    return std::nullopt;
  }
  return it->second;
}

void PeerManager::purge_stale(std::chrono::seconds timeout) {
  std::lock_guard<std::mutex> lk(mutex_);
  auto now = std::chrono::steady_clock::now();
  for (auto it = peers_.begin(); it != peers_.end();) {
    if (now - it->second.last_seen > timeout) {
      it = peers_.erase(it);
    } else {
      ++it;
    }
  }
}

} // namespace ittop
