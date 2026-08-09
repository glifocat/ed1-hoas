// Host-compiled tests for ed1_gambita_state.h. No ESPHome, no board.
//   c++ -std=c++17 -I include tests/test_gambita_state.cpp -o /tmp/test_gambita_state
#include <cassert>
#include <cstdio>
#include <string>

#include "ed1_gambita_state.h"

static void test_parses_every_protocol_state() {
  GambitaState out = GambitaState::Unknown;
  assert(gambita_parse_state("online", out) && out == GambitaState::Online);
  assert(gambita_parse_state("offline", out) && out == GambitaState::Offline);
  assert(gambita_parse_state("listening", out) && out == GambitaState::Listening);
  assert(gambita_parse_state("thinking", out) && out == GambitaState::Thinking);
  assert(gambita_parse_state("speaking", out) && out == GambitaState::Speaking);
  assert(gambita_parse_state("error", out) && out == GambitaState::Error);
}

static void test_rejects_anything_outside_the_enum() {
  GambitaState out = GambitaState::Listening;
  assert(!gambita_parse_state("sleeping", out));
  assert(!gambita_parse_state("", out));
  assert(!gambita_parse_state("Online", out));  // protocol is lowercase
  // A rejected parse must not clobber the last good state.
  assert(out == GambitaState::Listening);
}

static void test_listening_goes_stale_at_35s() {
  // MAX_HOLD_S=30 on the Pi caps a PTT press, so 35s is definitively broken.
  assert(gambita_apply_watchdog(GambitaState::Listening, 34999) == GambitaState::Listening);
  assert(gambita_apply_watchdog(GambitaState::Listening, 35000) == GambitaState::Stale);
}

static void test_thinking_and_speaking_go_stale_at_130s() {
  // MQTT_REPLY_TIMEOUT_S=120 on the Pi; 130s leaves margin.
  assert(gambita_apply_watchdog(GambitaState::Thinking, 129999) == GambitaState::Thinking);
  assert(gambita_apply_watchdog(GambitaState::Thinking, 130000) == GambitaState::Stale);
  assert(gambita_apply_watchdog(GambitaState::Speaking, 129999) == GambitaState::Speaking);
  assert(gambita_apply_watchdog(GambitaState::Speaking, 130000) == GambitaState::Stale);
}

static void test_resting_states_never_go_stale() {
  // Silence is the normal condition when nobody is talking to the assistant.
  assert(gambita_apply_watchdog(GambitaState::Online, 3600000) == GambitaState::Online);
  assert(gambita_apply_watchdog(GambitaState::Offline, 3600000) == GambitaState::Offline);
  assert(gambita_apply_watchdog(GambitaState::Error, 3600000) == GambitaState::Error);
  assert(gambita_apply_watchdog(GambitaState::Unknown, 3600000) == GambitaState::Unknown);
}

int main() {
  test_parses_every_protocol_state();
  test_rejects_anything_outside_the_enum();
  test_listening_goes_stale_at_35s();
  test_thinking_and_speaking_go_stale_at_130s();
  test_resting_states_never_go_stale();
  std::printf("all gambita state tests passed\n");
  return 0;
}
