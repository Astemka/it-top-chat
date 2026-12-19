#include "ittop/protocol.hpp"
#include <iostream>

int main() {
  ittop::Packet hello;
  hello.type = ittop::type_to_string(ittop::PacketType::HELLO);
  hello.sender_id = "1205";
  hello.nickname = "Ivan";
  hello.payload = "";

  std::string s = ittop::to_string(hello);
  std::cout << "to_string: " << s << "\n";

  auto p = ittop::parse(s);
  std::cout << "parse: " << (p ? "OK" : "FAIL") << "\n";

  std::string msg = "ITTOP|1|MSG|1205|Ivan|Привет, это личное сообщение!\n";
  auto pm = ittop::parse(msg);
  if (pm)
    std::cout << "MSG payload: [" << pm->payload << "]\n";

  std::cout << "мусор: " << (ittop::parse("garbage") ? "OK" : "FAIL") << "\n";
  std::cout << "без ITTOP: "
            << (ittop::parse("FOO|1|HELLO|1205|Ivan|") ? "OK" : "FAIL") << "\n";
  std::cout << "мало |: " << (ittop::parse("ITTOP|1|MSG|1205") ? "OK" : "FAIL")
            << "\n";
  return 0;
}
