#include "watchdog.h"

Watchdog::Watchdog(uint64_t timeout_ms)
  : timeout_ms_(timeout_ms), last_kick_ms_(0) {}

void Watchdog::kick(uint64_t now_ms) {
  last_kick_ms_.store(now_ms, std::memory_order_relaxed);
}

bool Watchdog::timeout(uint64_t now_ms) const {
  uint64_t last = last_kick_ms_.load(std::memory_order_relaxed);
  return (now_ms > last) && (now_ms - last > timeout_ms_);
}