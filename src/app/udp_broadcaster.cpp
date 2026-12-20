#include "ittop/app/udp_broadcaster.hpp"
#include "ittop/protocol.hpp"

#include <chrono>

namespace ittop::app {

UdpBroadcaster::UdpBroadcaster(net::UdpSocket &sock, std::string sender_id,
                               std::string nickname, std::string broadcast_addr,
                               std::atomic<bool> &running)
    : sock_(sock), sender_id_(std::move(sender_id)),
      nickname_(std::move(nickname)),
      broadcast_addr_(std::move(broadcast_addr)), running_(running) {}

UdpBroadcaster::~UdpBroadcaster() {
  stop();
  join();
}

void UdpBroadcaster::start() {
  thread_ = std::thread(&UdpBroadcaster::run, this);
}

void UdpBroadcaster::stop() { running_ = false; }

void UdpBroadcaster::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void UdpBroadcaster::run() {
  using namespace std::chrono_literals;

  Packet hello;
  hello.type = type_to_string(PacketType::HELLO);
  hello.sender_id = sender_id_;
  hello.nickname = nickname_;
  hello.payload = "";
  const std::string hello_str = to_string(hello);

  while (running_.load()) {
    try {
      sock_.send_to(hello_str, broadcast_addr_, kUdpPort);
    } catch (const std::exception &) {
    }

    for (int i = 0; i < 30 && running_.load(); ++i) {
      std::this_thread::sleep_for(100ms);
    }
  }

  Packet bye;
  bye.type = type_to_string(PacketType::BYE);
  bye.sender_id = sender_id_;
  bye.nickname = nickname_;
  bye.payload = "";
  const std::string bye_str = to_string(bye);

  try {
    sock_.send_to(bye_str, broadcast_addr_, kUdpPort);
  } catch (const std::exception &) {
  }
}

} // namespace ittop::app
