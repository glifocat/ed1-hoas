#pragma once
// Face drawing for the Gambita status panel.
//
// Templated on the display type so this needs neither ESPHome's display
// header nor its class name - both have moved between versions, the method
// names have not.
//
// COLOUR CONVENTION: the values below are literal RGB. If the empirical check
// on real hardware (plan Task 3 Step 9) finds the panel double-swapping - a
// red/green/blue bar sequence reading blue/green/red - exchange the first and
// third argument of every Color(...) call in this file. packages/display.yaml
// sets use_bgr: true while packages/display-colors.yaml documents its palette
// as already R/B-swapped, and only one of those can be right.

#include <cstdint>

#include "esphome/core/color.h"
#include "ed1_gambita_state.h"

// --- palette -----------------------------------------------------------
// Matches voice_ptt/leds.py so the board and the HAT speak the same language.
// speaking is lightened from leds.py's (0,0,255): pure blue on a black TFT is
// nearly unreadable, unlike a diffused LED.
static const esphome::Color GAMBITA_IDLE(0xb0, 0xb0, 0xb0);
static const esphome::Color GAMBITA_GREEN(0x00, 0xff, 0x00);
static const esphome::Color GAMBITA_AMBER(0xff, 0x8c, 0x00);
static const esphome::Color GAMBITA_BLUE(0x3a, 0x7b, 0xff);
static const esphome::Color GAMBITA_RED(0xff, 0x20, 0x20);
static const esphome::Color GAMBITA_GREY(0x77, 0x77, 0x77);

inline esphome::Color gambita_color(GambitaState st) {
  switch (st) {
    case GambitaState::Listening: return GAMBITA_GREEN;
    case GambitaState::Thinking:
    case GambitaState::Stale:     return GAMBITA_AMBER;
    case GambitaState::Speaking:  return GAMBITA_BLUE;
    case GambitaState::Error:
    case GambitaState::Offline:   return GAMBITA_RED;
    case GambitaState::Online:    return GAMBITA_IDLE;
    default:                      return GAMBITA_GREY;
  }
}

// --- primitives ESPHome does not provide --------------------------------

// No filled_rounded_rectangle in ESPHome (feature-requests#2953).
template <typename D>
void gambita_round_rect(D &it, int x, int y, int w, int h, int r,
                        esphome::Color c) {
  if (r * 2 > h) r = h / 2;
  if (r * 2 > w) r = w / 2;
  if (r < 1) { it.filled_rectangle(x, y, w, h, c); return; }
  it.filled_rectangle(x + r, y, w - 2 * r, h, c);
  it.filled_rectangle(x, y + r, w, h - 2 * r, c);
  it.filled_circle(x + r, y + r, r, c);
  it.filled_circle(x + w - r - 1, y + r, r, c);
  it.filled_circle(x + r, y + h - r - 1, r, c);
  it.filled_circle(x + w - r - 1, y + h - r - 1, r, c);
}

// No stroke width either. Offset perpendicular to the dominant axis: doing
// both axes at once fattens the ends into points, which showed up on the
// closed-eye bars as little arrowheads.
template <typename D>
void gambita_thick_line(D &it, int x1, int y1, int x2, int y2, int t,
                        esphome::Color c) {
  const int half = t / 2;
  const bool steep = (y2 - y1) * (y2 - y1) > (x2 - x1) * (x2 - x1);
  for (int i = -half; i <= half; i++) {
    if (steep) {
      it.line(x1 + i, y1, x2 + i, y2, c);
    } else {
      it.line(x1, y1 + i, x2, y2 + i, c);
    }
  }
}

// --- eye and mouth vocabulary -------------------------------------------
// Body region is y 22..111. Eyes sit at x 26..54 and 74..102.
static constexpr int GAMBITA_EYE_L_X = 26;
static constexpr int GAMBITA_EYE_R_X = 74;
static constexpr int GAMBITA_EYE_W = 28;

template <typename D>
void gambita_eyes_open(D &it, int y, int h, int dx, esphome::Color c) {
  gambita_round_rect(it, GAMBITA_EYE_L_X + dx, y, GAMBITA_EYE_W, h, 11, c);
  gambita_round_rect(it, GAMBITA_EYE_R_X + dx, y, GAMBITA_EYE_W, h, 11, c);
}

template <typename D>
void gambita_eyes_squint(D &it, int y, int dx, esphome::Color c) {
  gambita_round_rect(it, GAMBITA_EYE_L_X + dx, y, GAMBITA_EYE_W, 17, 8, c);
  gambita_round_rect(it, GAMBITA_EYE_R_X + dx, y, GAMBITA_EYE_W, 17, 8, c);
}

// Closed / asleep.
template <typename D>
void gambita_eyes_closed(D &it, int y, esphome::Color c) {
  gambita_thick_line(it, GAMBITA_EYE_L_X + 2, y, GAMBITA_EYE_L_X + GAMBITA_EYE_W - 2, y, 5, c);
  gambita_thick_line(it, GAMBITA_EYE_R_X + 2, y, GAMBITA_EYE_R_X + GAMBITA_EYE_W - 2, y, 5, c);
}

// Something failed.
template <typename D>
void gambita_eyes_cross(D &it, esphome::Color c) {
  gambita_thick_line(it, 28, 48, 52, 72, 5, c);
  gambita_thick_line(it, 52, 48, 28, 72, 5, c);
  gambita_thick_line(it, 76, 48, 100, 72, 5, c);
  gambita_thick_line(it, 100, 48, 76, 72, 5, c);
}

// Arcs approximated in three segments - ESPHome has no arc primitive.
template <typename D>
void gambita_mouth_smile(D &it, int y, esphome::Color c) {
  gambita_thick_line(it, 48, y, 56, y + 5, 4, c);
  gambita_thick_line(it, 56, y + 5, 72, y + 5, 4, c);
  gambita_thick_line(it, 72, y + 5, 80, y, 4, c);
}

template <typename D>
void gambita_mouth_frown(D &it, int y, esphome::Color c) {
  gambita_thick_line(it, 48, y + 5, 56, y, 4, c);
  gambita_thick_line(it, 56, y, 72, y, 4, c);
  gambita_thick_line(it, 72, y, 80, y + 5, 4, c);
}

template <typename D>
void gambita_mouth_flat(D &it, int x1, int x2, int y, esphome::Color c) {
  gambita_thick_line(it, x1, y, x2, y, 4, c);
}

// Three dots with a travelling emphasis.
template <typename D>
void gambita_dots(D &it, int x, int y, uint32_t now_ms, esphome::Color c) {
  const int phase = (now_ms / 350) % 3;
  for (int i = 0; i < 3; i++) {
    it.filled_circle(x + i * 14, y, i == phase ? 5 : 3, c);
  }
}

// --- the faces -----------------------------------------------------------

// Blink: ~120 ms every 4 s. Requires the display update_interval to be fast
// enough to land inside that window - see ed1-gambita.yaml, which sets 100ms.
inline bool gambita_is_blinking(uint32_t now_ms) {
  return (now_ms % 4000) < 120;
}

template <typename D>
void gambita_draw_face(D &it, GambitaState st, uint32_t now_ms) {
  const esphome::Color c = gambita_color(st);

  switch (st) {
    case GambitaState::Online:
      if (gambita_is_blinking(now_ms)) {
        gambita_eyes_closed(it, 61, c);
      } else {
        gambita_eyes_open(it, 46, 30, 0, c);
      }
      gambita_mouth_flat(it, 54, 74, 92, c);
      break;

    case GambitaState::Listening:
      // Wide open: no blink, it is paying attention.
      gambita_eyes_open(it, 42, 38, 0, c);
      gambita_mouth_smile(it, 92, c);
      break;

    case GambitaState::Thinking:
      // Squinted and shifted, looking away while it works.
      gambita_eyes_squint(it, 48, -4, c);
      gambita_mouth_flat(it, 56, 72, 92, c);
      // x=90 keeps the third dot (x+28, r=5) inside the 128px panel; at 96 it
      // rendered clipped against the right edge.
      gambita_dots(it, 90, 80, now_ms, c);
      break;

    case GambitaState::Speaking: {
      gambita_eyes_open(it, 44, 34, 0, c);
      // Mouth opens and closes on a ~600ms cycle.
      const int open = 6 + ((now_ms / 150) % 4) * 4;
      gambita_round_rect(it, 52, 94 - open / 2, 24, open, open / 2, c);
      break;
    }

    case GambitaState::Error:
      gambita_eyes_cross(it, c);
      gambita_mouth_frown(it, 93, c);
      break;

    case GambitaState::Offline:
      // Closed, not crossed: asleep rather than broken. Both are red, so the
      // eye shape is the only thing telling these two apart.
      gambita_eyes_closed(it, 60, c);
      gambita_mouth_frown(it, 91, c);
      break;

    case GambitaState::Stale:
      gambita_eyes_closed(it, 56, c);
      gambita_dots(it, 50, 74, now_ms, c);
      gambita_mouth_flat(it, 52, 76, 92, c);
      break;

    case GambitaState::Unknown:
    default: {
      // Must never resemble idle: claiming "all well" with no data at all is
      // the one lie this panel exists to avoid. Deliberately NOT a face -
      // eyes here read as a face with an expression, which is precisely the
      // wrong message when there is no information to express.
      const int t = 6;
      // Question mark: hook across the top, down the right, into the stem.
      gambita_thick_line(it, 52, 44, 76, 44, t, c);   // top bar
      gambita_thick_line(it, 76, 44, 76, 62, t, c);   // right side
      gambita_thick_line(it, 76, 62, 64, 62, t, c);   // turn in
      gambita_thick_line(it, 64, 62, 64, 76, t, c);   // stem
      it.filled_circle(64, 88, 4, c);                 // dot
      break;
    }
  }
}
