#include "ittop/app/udp_listener.hpp"
#include "ittop/protocol.hpp"

#include <chrono>

namespace ittop::app {

UdpListener::UdpListener(net::UdpSocket &sock, PeerManager &peers,
                         std::string own_sender_id, std::atomic<bool> &running)
    : sock_(sock), peers_(peers), own_sender_id_(std::move(own_sender_id)),
      running_(running) {}

UdpListener::~UdpListener() {
  stop();
  join();
}

void UdpListener::start() { thread_ = std::thread(&UdpListener::run, this); }

void UdpListener::stop() { running_ = false; }

void UdpListener::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void UdpListener::run() {
  using namespace std::chrono_literals;
  auto last_purge = std::chrono::steady_clock::now();

  while (running_.load()) {
    auto r = sock_.recv_from(2048);

    auto now = std::chrono::steady_clock::now();
    if (now - last_purge > 2s) {
      peers_.purge_stale(kPeerTimeout);
      last_purge = now;
    }

    if (!r) {
      continue;
    }

    auto pkt = parse(r->data);
    if (!pkt) {
      continue;
    }
    if (pkt->sender_id == own_sender_id_) {
      continue;
    }

    if (pkt->type == "HELLO") {
      PeerInfo info;
      info.sender_id = pkt->sender_id;
      info.nickname = pkt->nickname;
      info.ip = r->sender_ip;
      info.last_seen = now;
      peers_.update(info);
    } else if (pkt->type == "BYE") {
      peers_.remove(pkt->sender_id);
    }
  }
}

} // namespace ittop::app
