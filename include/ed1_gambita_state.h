#pragma once
// Pure state logic for the Gambita status panel.
//
// Deliberately free of ESPHome headers so it compiles on a host and can be
// unit-tested without a board. Everything here is a decision that can be
// WRONG; the drawing code, which can only be UGLY, lives in
// ed1_gambita_faces.h and is validated by eye in the simulator.

#include <cstdint>
#include <string>

enum class GambitaState : uint8_t {
  Unknown,    // never heard from the broker - NOT the same as idle
  Online,     // idle
  Listening,
  Thinking,
  Speaking,
  Error,
  Offline,
  Stale,      // derived locally: a transient state that stopped progressing
};

// Both bounds come from pi-voice's own configuration.
// MAX_HOLD_S=30 caps a PTT press; MQTT_REPLY_TIMEOUT_S=120 caps the agent.
static constexpr uint32_t GAMBITA_LISTENING_TIMEOUT_MS = 35000;
static constexpr uint32_t GAMBITA_TRANSIENT_TIMEOUT_MS = 130000;

// Maps a protocol state name to the enum. Returns false - leaving `out`
// untouched - for anything outside the protocol's closed enum, so an
// unrecognised value keeps the last good state instead of blanking the panel.
inline bool gambita_parse_state(const std::string &name, GambitaState &out) {
  if (name == "online") { out = GambitaState::Online; return true; }
  if (name == "offline") { out = GambitaState::Offline; return true; }
  if (name == "listening") { out = GambitaState::Listening; return true; }
  if (name == "thinking") { out = GambitaState::Thinking; return true; }
  if (name == "speaking") { out = GambitaState::Speaking; return true; }
  if (name == "error") { out = GambitaState::Error; return true; }
  return false;
}

// Promotes a transient state to Stale once it has stopped progressing.
// Resting states (Online, Offline, Error, Unknown) never expire: silence is
// the normal condition when nobody is using the assistant.
inline GambitaState gambita_apply_watchdog(GambitaState reported,
                                           uint32_t ms_since_update) {
  switch (reported) {
    case GambitaState::Listening:
      return ms_since_update >= GAMBITA_LISTENING_TIMEOUT_MS ? GambitaState::Stale
                                                             : reported;
    case GambitaState::Thinking:
    case GambitaState::Speaking:
      return ms_since_update >= GAMBITA_TRANSIENT_TIMEOUT_MS ? GambitaState::Stale
                                                             : reported;
    default:
      return reported;
  }
}
