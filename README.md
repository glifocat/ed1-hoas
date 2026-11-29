# ED1 Citilab Board - Home Assistant Integration

[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)
[![ESPHome](https://img.shields.io/badge/ESPHome-2026.x-brightgreen.svg)](https://esphome.io)
[![CI](https://github.com/glifocat/ed1-hoas/actions/workflows/esphome-check.yml/badge.svg)](https://github.com/glifocat/ed1-hoas/actions/workflows/esphome-check.yml)
[![ESP32](https://img.shields.io/badge/ESP32-supported-blue.svg)](https://www.espressif.com/en/products/socs/esp32)

ESPHome configuration for integrating the [ED1 Citilab](https://citilab.eu) ESP32 educational board with Home Assistant.

![ED1 Board](docs/images/ed1-board.png)

<p align="center">
  <img src="docs/images/ed1-front-angle.png" width="45%" alt="ED1 Front View">
  <img src="docs/images/ed1-back-angle.png" width="45%" alt="ED1 Back View">
</p>

> **Full documentation at [docs.glifo.cat](https://docs.glifo.cat/ed1-hoas/overview)** — hardware reference, ESPHome configuration guide, Home Assistant dashboards & automations, SmartIR integration, and more.

## Features

- **1.44" TFT Display** (ST7735) — device status, IP, temperature
- **6 Capacitive Touch Buttons** — binary sensors in Home Assistant
- **Light Sensor** — ambient light percentage
- **Buzzer** — PWM audio output + RTTTL melodies
- **IR Receiver** (38kHz) — remote control & SmartIR bridge
- **LED Matrix** (WS2812) — addressable RGB light via GPIO12
- **Stepper Motors** (2x 28BYJ-48) — via MCP23009 I/O expander
- **Bluetooth Proxy** — extends Home Assistant BLE range
- **WiFi Signal, CPU Temperature, Uptime** sensors

Supports both **Rev 1.0** and **Rev 2.3** boards. See the [hardware reference](https://docs.glifo.cat/ed1-hoas/hardware/overview) for revision differences.

## Quick Start

1. **Clone and configure:**

   ```bash
   git clone https://github.com/glifocat/ed1-hoas.git
   cp secrets.sample.yaml secrets.yaml
   # Edit secrets.yaml with your WiFi and API credentials
   ```

2. **Choose a sample configuration** and copy it along with `secrets.yaml`, `fonts/`, and `packages/` to your ESPHome config directory.

3. **Flash via ESPHome add-on** — the device auto-discovers in Home Assistant.

**[Full setup guide →](https://docs.glifo.cat/ed1-hoas/quick-start)**

### Sample Configurations

| File | Description |
| ---- | ----------- |
| `ed1-message.sample.yaml` | Message display with chat log (recommended) |
| `ed1-scene-deck.sample.yaml` | 6-button HA action deck with live display labels |
| `ed1-mqtt.sample.yaml` | Dashboard with MQTT messaging |
| `ed1-status.sample.yaml` | Status display (WiFi, sensors, uptime) |
| `ed1-smartir-detector.yaml` | IR code detector for SmartIR (Rev 2.3) |
| `ed1-smartir-detector-rev1.yaml` | IR code detector for SmartIR (Rev 1.0) |
| `ed1-robot-demo.yaml` | Interactive stepper motor robot demo |
| `ed1-stepper-test.yaml` | Stepper motor testing and calibration |
| `ed1-gpio-test.yaml` | MCP23009 GPIO diagnostic tool |

### Proof of concept (not supported)

`ed1-gambita.yaml` is a personal experiment kept here as a worked example, not
a config to copy. It drives the display from an external MQTT status topic,
showing a voice assistant's state as one of eight animated faces — but it is
hardwired to one private setup (a specific broker, the NanoClaw v1 topic
layout, Spanish labels), so anywhere else it just shows "unknown".

Two parts of it *are* reusable, both under `include/`:

- `ed1_gambita_state.h` — state parsing and a watchdog with **no ESPHome
  dependency**, so it compiles and is unit-tested on a normal machine.
- `ed1_gambita_faces.h` — the drawing, templated on the display type.

`tests/render_faces.cpp` rasterises that real drawing code into an image on
your laptop, which makes display work reviewable with no board attached.

What it does, how to try it and its limits:
[docs/voice-status-panel.md](docs/voice-status-panel.md).

### Scene Deck setup

The scene deck turns the ED1 into a physical Home Assistant remote — no
automations to write, no entity IDs to copy:

1. Flash `ed1-scene-deck.sample.yaml`
2. Import the companion blueprint:

   [![Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled.](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2Fglifocat%2Fed1-hoas%2Fblob%2Fmain%2Fha%2Fblueprints%2Fed1_scene_deck.yaml)

3. Create an automation from it and pick an action per button (real pickers —
   scenes, scripts, or any action sequence)
4. Edit the button labels on the deck's device page in HA — type the text
   and **press Enter** to commit (the field sends nothing until you do);
   the display updates live

## Use as Remote Packages

You don't need to clone this repo — ESPHome can pull the packages straight
from GitHub. Credentials are injected via substitutions, because remote
packages can't read your `secrets.yaml` directly:

```yaml
substitutions:
  device_name: ed1-livingroom
  friendly_name: ED1 Living Room
  ap_ssid: ED1-LivingRoom-Rescue
  # Credentials injected into the packages
  wifi_ssid: !secret wifi_ssid
  wifi_password: !secret wifi_password
  fallback_ap_password: !secret fallback_ap_password
  api_encryption_key: !secret api_encryption_key
  ota_password: !secret ota_password
  # Fonts resolve against YOUR config dir, so point pixelmix at this repo
  pixelmix_font: "https://raw.githubusercontent.com/glifocat/ed1-hoas/main/fonts/pixelmix/pixelmix.ttf"

packages:
  ed1:
    url: https://github.com/glifocat/ed1-hoas
    ref: v1.1.0  # pin a release tag (or use main to track latest)
    refresh: 1d
    files:
      - packages/display-colors.yaml
      - packages/display-layout.yaml
      - packages/core.yaml
      - packages/hardware.yaml
      - packages/display.yaml
      - packages/fonts.yaml
      - packages/buzzer.yaml
      - packages/buttons.yaml
      - packages/sensors.yaml
```

Notes:

- **Pin `ref:` to a release tag** for reproducible builds. Releases follow
  SemVer — substitution or component ID renames only happen in major versions.
- **Package dependencies:** `buttons.yaml` needs `buzzer.yaml` (button sounds),
  and `display.yaml` needs `hardware.yaml`, `fonts.yaml`, `display-colors.yaml`
  and `display-layout.yaml`. The list above is a working baseline.
- **MQTT:** add `packages/mqtt.yaml` to the list and provide `mqtt_broker`,
  `mqtt_user` and `mqtt_password` substitutions.

## Prerequisites

- [Home Assistant](https://www.home-assistant.io/) with [ESPHome Add-on](https://esphome.io/guides/getting_started_hassio.html)
- ED1 Citilab Board (Rev 1.0 or Rev 2.3)
- USB-C cable + [CP210x USB Driver](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers)

## File Structure

```
ed1-hoas/
├── ed1-*.yaml                     # Sample configurations
├── secrets.sample.yaml            # Credentials template
├── packages/                      # Modular ESPHome components
│   ├── core.yaml                  # ESP32, logger, API, OTA, WiFi
│   ├── hardware.yaml              # SPI and I2C buses
│   ├── display.yaml               # TFT ST7735 display
│   ├── display-colors.yaml        # Color palette definitions
│   ├── display-layout.yaml        # Screen layout constants
│   ├── display-settings.yaml      # Runtime display theme settings
│   ├── fonts.yaml                 # Fonts + Material Symbols icons
│   ├── buzzer.yaml                # PWM output + RTTTL melodies
│   ├── buttons.yaml               # 6 capacitive touch buttons
│   ├── sensors.yaml               # WiFi, uptime, temp, light sensors
│   ├── bluetooth.yaml             # BLE tracker + proxy
│   ├── ir-receiver.yaml           # 38kHz IR receiver
│   ├── ir-transmitter.yaml        # IR transmitter (Rev 1.0, experimental)
│   ├── led-matrix.yaml            # 32x8 WS2812B LED matrix
│   ├── mqtt.yaml                  # MQTT broker connectivity (optional)
│   └── stepper.yaml               # 28BYJ-48 stepper motors via MCP23009
├── fonts/                         # Pixelmix font
├── scripts/                       # Utility scripts
├── docs/                          # Hardware reference files
│   ├── images/                    # Board photos (CC BY-SA 4.0)
│   └── datasheets/                # Component PDFs
├── CHANGELOG.md
├── CONTRIBUTING.md
├── LICENSE
└── NOTICE
```

## Contributing

Want to contribute? Read the [contributing guidelines](CONTRIBUTING.md) to get started.

## Thanks

- **Created and maintained by** — [glifocat](https://github.com/glifocat)
- **Original hardware documentation and advice** — [vcasado](https://github.com/vcasado)
- **ED1 Board** — [Citilab Edutec](https://citilab.eu)
- **ESPHome** — [esphome.io](https://esphome.io)

## Sponsors

- **[Mintlify](https://www.mintlify.com/oss-program?utm_campaign=poweredBy&utm_medium=referral&utm_source=glifocat)** — free Pro plan through the Mintlify OSS Program
- **[Kilo Code](https://kilo.ai/oss)** — enterprise access through the Kilo OSS Program

## Third-party licenses

- **Board images** — [Citilab Market](https://market.citilab.eu/es/producte/placa-ed1/) (CC BY-SA 4.0)
- **Pixelmix font** — [Andrew Tyler](https://www.andrewtyler.net) (CC BY-NC-ND 3.0)

This project is licensed under the [Apache License 2.0](LICENSE). See [NOTICE](NOTICE) for details.

## Links

- [Full Documentation](https://docs.glifo.cat/ed1-hoas/overview)
- [ESPHome Documentation](https://esphome.io/)
- [Home Assistant](https://www.home-assistant.io/)
- [Citilab](https://citilab.eu)
