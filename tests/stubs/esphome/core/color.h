#pragma once
// Minimal stand-in for ESPHome's Color, so the face-drawing header can be
// compiled and rasterised on a host. Test harness only - never shipped.

#include <cstdint>

namespace esphome {

struct Color {
  uint8_t r, g, b;
  constexpr Color() : r(0), g(0), b(0) {}
  constexpr Color(uint8_t red, uint8_t green, uint8_t blue)
      : r(red), g(green), b(blue) {}
};

}  // namespace esphome
