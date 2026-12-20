#pragma once

#include "ittop/peer_manager.hpp"

#include <atomic>
#include <mutex>
#include <string>

namespace ittop::app {

class ConsoleUI {
public:
  ConsoleUI(PeerManager &peers, std::string own_sender_id,
            std::string own_nickname, std::atomic<bool> &running,
            std::mutex &console_mutex);

  void run();

private:
  void cmd_list();
  void cmd_msg(const std::string &target_id, const std::string &text);
  void cmd_exit();

  PeerManager &peers_;
  std::string own_sender_id_;
  std::string own_nickname_;
  std::atomic<bool> &running_;
  std::mutex &console_mutex_;
};

} // namespace ittop::app
