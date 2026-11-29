# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.1.0] - 2026-11-29

### Added

- **Experimental:** ED1 as an ambient status panel for a voice assistant
  (`ed1-gambita.yaml`), a proof of concept that shows one of eight animated
  faces from an MQTT status topic. It is wired to one private setup and is not
  a supported sample; the reusable parts are `include/ed1_gambita_state.h` and
  `include/ed1_gambita_faces.h`. See
  [docs/voice-status-panel.md](docs/voice-status-panel.md).
  ([#27](https://github.com/glifocat/ed1-hoas/pull/27))

### Changed

- CI now pins ESPHome **2026.11.1** (was 2026.6.4). `min_version` stays at
  2026.1.0. ([#28](https://github.com/glifocat/ed1-hoas/pull/28), closes
  [#26](https://github.com/glifocat/ed1-hoas/issues/26))
- README remote packages example pinned to `v1.0.1`, so new consumers get the
  touch-threshold fix. ([#23](https://github.com/glifocat/ed1-hoas/pull/23))
- `AGENTS.md` documents the touch-threshold gotcha and the `ha/` directory.
  ([#25](https://github.com/glifocat/ed1-hoas/pull/25))

### Fixed

- Scene deck label entities no longer show the device name twice in Home
  Assistant (e.g. "ED1 Scene Deck ED1 Scene Deck X Label"). Existing decks: the
  entity IDs change, so the stored label values reset to "-" after flashing and
  have to be entered again once.
  ([#24](https://github.com/glifocat/ed1-hoas/pull/24))

## [1.0.1] - 2026-07-07

### Fixed

- Phantom touch-button presses: all six `esp32_touch` thresholds calibrated to
  420, below the measured idle band.
  ([#22](https://github.com/glifocat/ed1-hoas/pull/22))

## [1.0.0] - 2026-07-07

First tagged release. See the
[release notes](https://github.com/glifocat/ed1-hoas/releases/tag/v1.0.0).

[1.1.0]: https://github.com/glifocat/ed1-hoas/compare/v1.0.1...v1.1.0
[1.0.1]: https://github.com/glifocat/ed1-hoas/compare/v1.0.0...v1.0.1
[1.0.0]: https://github.com/glifocat/ed1-hoas/releases/tag/v1.0.0
