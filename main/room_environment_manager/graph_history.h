#ifndef GRAPH_HISTORY_H
#define GRAPH_HISTORY_H

#include <algorithm>
#include "humidifier_protocol.h"

#define GRAPH_DATA_INTERVAL 10 // minutes
#define GRAPH_DATA_1_DAY (24 * 60 / GRAPH_DATA_INTERVAL)
constexpr int GRAPH_DATA_INTERVAL_SECONDS = GRAPH_DATA_INTERVAL * 60;

struct Humidifier_run_time {
  uint16_t weak_seconds = 0;
  uint16_t strong_seconds = 0;

  void add(uint8_t state, uint16_t seconds) {
    if (state == HM_WEAK) weak_seconds += seconds;
    if (state == HM_STRONG) strong_seconds += seconds;
  }
};

class Humidifier_history {
  struct Slot {
    uint32_t number = 0;
    Humidifier_run_time run;
  };
  Slot slots[GRAPH_DATA_1_DAY];
  int64_t observed_at = 0;
  int64_t expires_at = 0;
  uint8_t observed_state = HM_UNKNOWN;

public:
  void observe(int64_t now, uint8_t state, uint32_t valid_seconds) {
    if (now <= 0) return;
    if (now < observed_at) {
      // Drop intervals if the wall clock moves backwards to avoid double counting.
      for (auto &slot : slots) slot = Slot{};
    } else if (observed_state == HM_WEAK || observed_state == HM_STRONG) {
      const int64_t end = std::min(now, expires_at);
      for (int64_t start = observed_at; start < end;) {
        const uint32_t number = start / GRAPH_DATA_INTERVAL_SECONDS;
        const int64_t boundary = start - start % GRAPH_DATA_INTERVAL_SECONDS + GRAPH_DATA_INTERVAL_SECONDS;
        const int64_t until = std::min(end, boundary);
        Slot &slot = slots[number % GRAPH_DATA_1_DAY];
        if (slot.number != number) {
          slot.run = {};
          slot.number = number;
        }
        slot.run.add(observed_state, until - start);
        start = until;
      }
    }
    observed_at = now;
    expires_at = now + valid_seconds;
    observed_state = state;
  }

  Humidifier_run_time run_time(int64_t number, int64_t now) const {
    if (number < 0) return {};
    const Slot &slot = slots[number % GRAPH_DATA_1_DAY];
    Humidifier_run_time run = slot.number == number ? slot.run : Humidifier_run_time{};
    const int64_t slot_start = number * GRAPH_DATA_INTERVAL_SECONDS;
    const int64_t start = std::max(observed_at, slot_start);
    const int64_t end = std::min(std::min(now, expires_at), slot_start + GRAPH_DATA_INTERVAL_SECONDS);
    if (start < end) run.add(observed_state, end - start);
    return run;
  }
};

#endif
