#pragma once

#include <ittop/net/net_common.hpp>

namespace ittop::net {

struct RecvResult {
  std::string data;
  std::string sender_ip;
};

} // namespace ittop::net
