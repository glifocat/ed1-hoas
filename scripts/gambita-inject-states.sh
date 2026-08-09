#!/usr/bin/env bash
# Drives the ED1 Gambita panel through every state over MQTT.
#
# Usage: MQTT_PASSWORD=... ./scripts/gambita-inject-states.sh [broker] [user]
#
# Leaves the topic holding a retained "online" so the panel is not left
# showing a state that never really happened.
set -euo pipefail

BROKER="${1:-192.168.8.101}"
USER="${2:-ed1-panel}"
TOPIC="nanoclaw/v1/devices/pi-voice/status"
: "${MQTT_PASSWORD:?set MQTT_PASSWORD}"

# Envelopes must be protocol-valid, not merely enough for the panel to parse.
# NanoClaw validates every message on this topic and answers an invalid one
# with a real error event on .../events - which the panel then correctly
# displays as a failure. Omitting msg_id here made the test harness generate
# the very errors it appeared to be revealing.
# uuidgen ships with macOS but not with a minimal Debian, which is exactly
# where this tends to get run from.
gen_uuid() {
  if command -v uuidgen >/dev/null 2>&1; then
    uuidgen | tr '[:upper:]' '[:lower:]'
  elif [ -r /proc/sys/kernel/random/uuid ]; then
    cat /proc/sys/kernel/random/uuid
  else
    python3 -c 'import uuid; print(uuid.uuid4())'
  fi
}

pub() {
  local state="$1" detail="${2:-}"
  local msg_id ts payload
  msg_id=$(gen_uuid)
  ts=$(date -u +%Y-%m-%dT%H:%M:%S.000Z)
  payload=$(printf \
    '{"v":1,"msg_id":"%s","ts":"%s","device_id":"pi-voice","state":"%s","detail":"%s"}' \
    "$msg_id" "$ts" "$state" "$detail")
  echo "-> $state ${detail:+($detail)}"
  mosquitto_pub -h "$BROKER" -u "$USER" -P "$MQTT_PASSWORD" \
    -t "$TOPIC" -q 1 -r -m "$payload"
  sleep 4
}

pub online     "inject"
pub listening  "inject"
pub thinking   "inject"
pub speaking   "inject"
pub error      "injected failure"
pub offline    "inject"
pub online     "inject"

echo "done - topic left retaining 'online'"
