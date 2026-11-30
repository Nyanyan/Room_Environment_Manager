#include <cassert>
#include <cfloat>
#include <iostream>
#include "humidifier_pid.h"

static void test_room_response(double initial, double off_equilibrium, double weak_equilibrium,
                               double strong_equilibrium, double room_seconds, uint32_t reach_by_ms) {
  constexpr double target = 50;
  constexpr double sample_seconds = HM_PID_SAMPLE_MS / 1000.0;
  const double equilibrium[] = {off_equilibrium, weak_equilibrium, strong_equilibrium};
  HmPid pid;
  double humidity = initial;
  double sensor = initial;
  uint8_t state = HM_OFF;
  uint32_t last_switch = 0;
  bool reached = false;
  for (uint32_t now = 0; now <= 5400000; now += HM_PID_SAMPLE_MS) {
    pid.update(target, sensor, now);
    if (now == 0 || now - last_switch >= HM_SWITCH_INTERVAL_MS) {
      const uint8_t desired = pid.state(state);
      if (desired != state) {
        state = desired;
        last_switch = now;
      }
    }
    if (now <= reach_by_ms && humidity >= target) reached = true;
    assert(humidity <= target + 1.0);
    if (now >= reach_by_ms + 600000) assert(humidity >= target - 1.0);
    const double level = equilibrium[state];
    humidity = level + (humidity - level) * exp(-sample_seconds / room_seconds);
    sensor = humidity + (sensor - humidity) * exp(-sample_seconds / 60.0);
  }
  assert(reached);
}

int main() {
  HmPid pid;
  assert(!hm_valid_humidity(NAN) && !hm_valid_humidity(INFINITY));
  assert(!hm_valid_humidity(FLT_MAX) && !hm_valid_humidity(-1) && !hm_valid_humidity(101));
  assert(hm_valid_humidity(0) && hm_valid_humidity(100));
  assert(pid.update(50, 30, 0));
  assert(pid.output == 100 && pid.state(HM_OFF) == HM_STRONG);
  for (uint32_t now = 30000; now <= 3600000; now += 30000) pid.update(50, 30, now);
  assert(pid.integral == 0); // one hour of saturation must not wind up
  pid.update(50, 55, 3630000);
  assert(pid.output == 0 && pid.state(HM_STRONG) == HM_OFF);

  pid.reset();
  pid.update(50, 49, 0);
  assert(pid.state(HM_OFF) == HM_WEAK);
  const double initial = pid.output;
  pid.update(50, 49, 30000);
  assert(pid.output > initial); // integral compensates steady humidity loss
  pid.update(50, 49.5, 60000);
  assert(pid.filtered_rate > 0 && pid.output < HM_PID_KP * 0.5 + pid.integral);
  assert(pid.filtered_rate < 1.0 / 30); // derivative is filtered
  assert(!pid.update(50, 49.5, 60001));
  assert(!pid.update(50, NAN, 90000) && !pid.initialized);
  pid.update(100, 0, 0);
  assert(pid.output == 100);
  pid.update(0, 0, 30000);
  assert(pid.output == 0);
  pid.reset();
  pid.update(50, 48, UINT32_MAX - 15000);
  assert(pid.update(50, 48, 15000)); // millis rollover
  pid.update(50, 48, 500000);
  assert(pid.integral == 0 && pid.filtered_rate == 0); // long sample gap
  pid.output = 20;
  assert(pid.state(HM_OFF) == HM_OFF && pid.state(HM_WEAK) == HM_WEAK);
  pid.output = 60;
  assert(pid.state(HM_STRONG) == HM_STRONG && pid.state(HM_WEAK) == HM_WEAK);

  // At one percentage point below target, weak output alone may not suffice.
  pid.reset();
  for (uint32_t now = 0; now <= 600000; now += HM_PID_SAMPLE_MS) pid.update(50, 49, now);
  assert(pid.state(HM_WEAK) == HM_STRONG);
  // Both simulated rooms need strong output to reach the target. Weak output
  // alone plateaus below it, even if auto is enabled just below the target.
  test_room_response(49.7, 44, 48, 54, 900, 1200000);
  test_room_response(48.5, 41, 45, 50.5, 1200, 2400000);
  std::cout << "PID: limits, I/D response, hysteresis, rollover and simulated target attainment passed\n";
}
