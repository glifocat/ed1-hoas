// Rasterises the real face-drawing code to a PPM contact sheet on the host.
//
// gambita_draw_face is templated on the display type precisely so it does not
// depend on ESPHome's display header; that same property lets a mock display
// stand in here. This runs the SHIPPING drawing code, not a re-implementation,
// so what you see is what the panel draws.
//
//   c++ -std=c++17 -I include -I tests/stubs tests/render_faces.cpp \
//       -o /tmp/render_faces && /tmp/render_faces > /tmp/faces.ppm
//
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "esphome/core/color.h"
#include "ed1_gambita_faces.h"

// --- a display that writes pixels into a buffer -------------------------
// Implements only the methods the face code actually calls.
struct MockDisplay {
  static constexpr int W = 128;
  static constexpr int H = 128;
  std::vector<uint8_t> px;

  MockDisplay() : px(W * H * 3, 0) {}

  void set(int x, int y, esphome::Color c) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    const size_t i = (static_cast<size_t>(y) * W + x) * 3;
    px[i] = c.r;
    px[i + 1] = c.g;
    px[i + 2] = c.b;
  }

  void fill(esphome::Color c) {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) set(x, y, c);
  }

  void filled_rectangle(int x, int y, int w, int h, esphome::Color c) {
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++) set(x + i, y + j, c);
  }

  void filled_circle(int cx, int cy, int r, esphome::Color c) {
    for (int j = -r; j <= r; j++)
      for (int i = -r; i <= r; i++)
        if (i * i + j * j <= r * r) set(cx + i, cy + j, c);
  }

  void line(int x1, int y1, int x2, int y2, esphome::Color c) {
    int dx = std::abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
    int dy = -std::abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
    int err = dx + dy;
    while (true) {
      set(x1, y1, c);
      if (x1 == x2 && y1 == y2) break;
      const int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x1 += sx; }
      if (e2 <= dx) { err += dx; y1 += sy; }
    }
  }

  void horizontal_line(int x, int y, int w, esphome::Color c) {
    for (int i = 0; i < w; i++) set(x + i, y, c);
  }
};

// --- contact sheet -------------------------------------------------------
static constexpr int COLS = 4;
static constexpr int ROWS = 2;
static constexpr int SCALE = 2;
static constexpr int GAP = 4;
static constexpr int CELL = MockDisplay::W * SCALE + GAP;

int main() {
  // Rendered at a timestamp where the animated states are mid-cycle and idle
  // is NOT blinking, so every face shows its resting form.
  const uint32_t kNow = 1500;

  const GambitaState kStates[COLS * ROWS] = {
      GambitaState::Unknown,  GambitaState::Online, GambitaState::Listening,
      GambitaState::Thinking, GambitaState::Speaking, GambitaState::Error,
      GambitaState::Offline,  GambitaState::Stale,
  };

  const int sheet_w = COLS * CELL + GAP;
  const int sheet_h = ROWS * CELL + GAP;
  std::vector<uint8_t> sheet(static_cast<size_t>(sheet_w) * sheet_h * 3, 40);

  for (int n = 0; n < COLS * ROWS; n++) {
    MockDisplay d;
    d.fill(esphome::Color(0, 0, 0));
    gambita_draw_face(d, kStates[n], kNow);
    // Header and footer rules, so the body region is judged in its real space.
    d.horizontal_line(0, 20, MockDisplay::W, esphome::Color(0x33, 0x33, 0x33));
    d.horizontal_line(0, 111, MockDisplay::W, esphome::Color(0x33, 0x33, 0x33));

    const int ox = GAP + (n % COLS) * CELL;
    const int oy = GAP + (n / COLS) * CELL;
    for (int y = 0; y < MockDisplay::H * SCALE; y++) {
      for (int x = 0; x < MockDisplay::W * SCALE; x++) {
        const size_t src = (static_cast<size_t>(y / SCALE) * MockDisplay::W + x / SCALE) * 3;
        const size_t dst = (static_cast<size_t>(oy + y) * sheet_w + ox + x) * 3;
        sheet[dst] = d.px[src];
        sheet[dst + 1] = d.px[src + 1];
        sheet[dst + 2] = d.px[src + 2];
      }
    }
  }

  std::printf("P6\n%d %d\n255\n", sheet_w, sheet_h);
  std::fwrite(sheet.data(), 1, sheet.size(), stdout);
  return 0;
}
