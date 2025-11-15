
#include <atomic>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <jsoncpp/json/json.h>
#include <memory>
#include <random>
#include <sstream>
#include <string>

std::string uuid() {
  std::stringstream ss;
  std::random_device rd;
  std::mt19937 generator(rd());
  std::uniform_int_distribution<> dis(0, 255);
  for (int i = 0; i < 8; i++) {
    if (i == 4 || i == 6)
      ss << "-";
    ss << std::setw(2) << std::setfill('0') << std::hex << dis(generator);
  }
  ss << "-";

  static std::atomic<size_t> seq(1);
  size_t cur = seq.fetch_add(1);
  for (int i = 7; i >= 0; i--) {
    ss << std::setw(2) << std::setfill('0') << std::hex << ((cur >> (i * 8)) & 0xff);
  }
  return ss.str();
}

int main() {
  for (int i = 0; i < 10; i++) {
    std::cout << uuid() << std::endl;
  }
  return 0;
}