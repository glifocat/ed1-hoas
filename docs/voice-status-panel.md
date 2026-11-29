# Voice assistant status panel (experimental)

> **Status: proof of concept, not a supported sample.** Added in v1.1.0
> ([#27](https://github.com/glifocat/ed1-hoas/pull/27)).

`ed1-gambita.yaml` turns the ED1 into an ambient status panel for a voice
assistant. The board subscribes to the assistant's MQTT status topic and shows
what it is doing as one of eight animated faces. It has been running on an ED1
Rev 2.0 against a live assistant since 9 August 2026.

## What it does

- Subscribes to a status topic and an events topic. It never publishes to
  them; the only thing it publishes is its own `online`/`offline` status under
  `ed1/<device_name>/status`.
- Faces: `online` (idle), `listening`, `thinking`, `speaking`, `error`,
  `offline`, plus two local states: `unknown` (nothing received from the broker
  yet) and `stale` (a transient state that stopped progressing).
- Watchdog: `listening` expires after 35 s and `thinking`/`speaking` after
  130 s, then the panel shows `stale`. The timeouts come from the publisher's
  own limits. Resting states never expire.
- The header shows the ED1's own MQTT link (green dot) and the time over SNTP.
  The dot is about the panel, not the assistant: when the assistant is offline
  the dot stays green.
- Payloads with a protocol version other than `v: 1`, or with a state outside
  the list above, are ignored and logged.

## How to try it

It is a standalone config, not a package you add to another config.

1. Add the MQTT entries from `secrets.sample.yaml` to your `secrets.yaml`:
   `mqtt_broker`, plus `ed1_panel_mqtt_user` and `ed1_panel_mqtt_password`
   (a separate broker account that only needs to read the status topics).
2. Point `gambita_status_topic` and `gambita_events_topic` in the
   `substitutions:` block at your assistant's topics. Your publisher has to
   send the same JSON envelope (`{"v": 1, "state": "...", "detail": "..."}` on
   the status topic, `{"type": "error", "message": "..."}` on the events topic).
3. `esphome run ed1-gambita.yaml`.

To see the faces without hardware or a broker:

- `ed1-gambita-wokwi.yaml` cycles all eight faces every 3 seconds in the Wokwi
  simulator (no MQTT, no secrets).
- `tests/render_faces.cpp` renders the real drawing code to an image on your
  computer:

  ```bash
  c++ -std=c++17 -I include -I tests/stubs tests/render_faces.cpp -o /tmp/r && /tmp/r > faces.ppm
  ```

- `scripts/gambita-inject-states.sh` drives a real panel through every state
  over MQTT.

## Limits

- **Hardwired to one setup.** Default topics, the NanoClaw v1 message layout
  and the Spanish labels match one private installation. With any other
  publisher it shows `unknown` until you adapt the topics and the payload.
- **Not part of the remote packages.** The headers live in `include/`, outside
  `packages/`, so the remote packages example does not pull them in.
- **Colours:** this config uses literal RGB values for every asymmetric colour,
  because `packages/display-colors.yaml` currently renders red as blue and
  yellow as cyan on real hardware (see the header of `ed1-gambita.yaml`). That
  package is not changed in this release.
- The `thinking` face is less clear than the other seven.
- Tested on one board (Rev 2.0). Rev 1.0 and Rev 2.3 are untested.

## Reusable parts

- `include/ed1_gambita_state.h`: state parsing and the watchdog, with no
  ESPHome dependency, unit-tested on the host
  (`c++ -std=c++17 -I include tests/test_gambita_state.cpp -o /tmp/t && /tmp/t`).
- `include/ed1_gambita_faces.h`: the drawing, templated on the display type.
