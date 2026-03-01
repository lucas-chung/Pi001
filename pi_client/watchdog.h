#pragma once
#include <atomic>
#include <cstdint>

class Watchdog {
public:
  explicit Watchdog(uint64_t timeout_ms);
  void kick(uint64_t now_ms);
  bool timeout(uint64_t now_ms) const;

private:
  uint64_t timeout_ms_;
  std::atomic<uint64_t> last_kick_ms_;
};