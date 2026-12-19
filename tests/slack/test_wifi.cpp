#include <cassert>
#include <iostream>
#include "Arduino.h"

#define WIFI_SSID "first"
#define WIFI_PASS "first-password"
char second_ssid[] = "second";
#define WIFI_SSID_2 second_ssid
#define WIFI_PASS_2 "second-password"

constexpr int WIFI_STA = 1, WL_CONNECTED = 3;
struct FakeWiFi {
  bool auto_reconnect = true;
  size_t connect_on_attempt = 1;
  std::vector<std::string> attempts;
  void persistent(bool) {}
  void mode(int) {}
  void setSleep(bool) {}
  void setAutoReconnect(bool enabled) { auto_reconnect = enabled; }
  void disconnect(bool, bool) {}
  void begin(const std::string &ssid, const std::string &password) {
    assert(!auto_reconnect);
    assert(!ssid.empty() && password == ssid + "-password");
    attempts.push_back(ssid);
    assert(attempts.size() <= connect_on_attempt);
  }
  int status() { return attempts.size() == connect_on_attempt ? WL_CONNECTED : 0; }
} WiFi;

std::vector<std::string> lcd;
void display_clear() { lcd.clear(); }
void display_print(int, int, const char *text) { lcd.emplace_back(text); }
void log_network_diagnostics(const char *) {}
#include "wifi_under_test.inc"

void check_attempts(const std::vector<std::string> &expected) {
  WiFi.attempts.clear();
  WiFi.connect_on_attempt = expected.size();
  const auto start = millis();
  assert(ensure_wifi_connected_and_settled());
  assert(WiFi.attempts == expected);
  assert(WiFi.auto_reconnect);
  assert(millis() - start >= (expected.size() - 1) * 10000);
  assert(millis() - g_last_wifi_connect_ms == 1500);
}

int main() {
  check_attempts({"first"});
  check_attempts({"first", "second"});
  check_attempts({"first", "second", "first"});
  check_attempts({"first", "second", "first", "second", "first", "second", "first"});
  assert(!lcd.empty());
  for (const auto &line : lcd) assert(line.find("password") == std::string::npos);
  for (const auto &line : Serial.lines) assert(line.find("password") == std::string::npos);

  second_ssid[0] = '\0';
  check_attempts({"first", "first"});
  std::cout << "Wi-Fi priority, fallback, retry and single-network tests passed\n";
}
