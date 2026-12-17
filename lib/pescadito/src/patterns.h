// The patterns the central can show. Pure math, so it's tested on the computer.
#pragma once

#include <stdint.h>

#include "protocol.h"

namespace pescadito {

enum class Pattern : uint8_t {
  kSolid, kSlow, kFast, kDouble, kBreathe, kFlash, kWave, kRainbow
};

struct PatternName {
  const char* name;
  Pattern pattern;
};

constexpr PatternName kPatterns[] = {
    {"fijo", Pattern::kSolid},       {"lento", Pattern::kSlow},
    {"rapido", Pattern::kFast},      {"doble", Pattern::kDouble},
    {"respirar", Pattern::kBreathe}, {"destello", Pattern::kFlash},
    {"onda", Pattern::kWave},        {"arcoiris", Pattern::kRainbow},
};

struct Show {
  Pattern pattern;
  Rgb color;           // ignored by kRainbow
  uint8_t brightness;  // 0..255
};

// Color wheel: 0..255 goes red -> green -> blue -> red.
inline Rgb wheel(uint8_t pos) {
  if (pos < 85) return {uint8_t(255 - pos * 3), uint8_t(pos * 3), 0};
  if (pos < 170) {
    pos -= 85;
    return {0, uint8_t(255 - pos * 3), uint8_t(pos * 3)};
  }
  pos -= 170;
  return {uint8_t(pos * 3), 0, uint8_t(255 - pos * 3)};
}

inline Rgb scale(Rgb c, uint8_t level) {
  return {uint8_t(c.r * level / 255), uint8_t(c.g * level / 255),
          uint8_t(c.b * level / 255)};
}

// Position within a repeating cycle, 0..255.
inline uint8_t phaseOf(uint32_t ms, uint32_t periodMs) {
  return static_cast<uint8_t>((ms % periodMs) * 256 / periodMs);
}

// Fades 0 -> 255 -> 0 over one cycle. Squared, so it looks even to the eye.
inline uint8_t fade(uint8_t phase) {
  const uint16_t up = phase < 128 ? phase * 2 : (255 - phase) * 2;
  return static_cast<uint8_t>(up * up / 255);
}

// Color of one light, `ms` after the show started. Blinking stays at or below
// 2 per second: faster flashing can trigger photosensitive epilepsy.
inline Rgb lightColor(const Show& show, uint8_t index, uint32_t ms) {
  const uint8_t offset = static_cast<uint8_t>(index * 256 / kLightCount);
  uint8_t level = 255;
  Rgb color = show.color;
  switch (show.pattern) {
    case Pattern::kSolid:
      break;
    case Pattern::kSlow:
      level = ms % 3000 < 1500 ? 255 : 0;
      break;
    case Pattern::kFast:
      level = ms % 500 < 250 ? 255 : 0;
      break;
    case Pattern::kDouble: {
      const uint32_t t = ms % 2000;
      level = t < 200 || (t >= 500 && t < 700) ? 255 : 0;
      break;
    }
    case Pattern::kBreathe:
      level = fade(phaseOf(ms, 4000));
      break;
    case Pattern::kFlash:
      level = ms % 2000 < 150 ? 255 : 0;
      break;
    case Pattern::kWave:
      level = fade(static_cast<uint8_t>(phaseOf(ms, 3000) - offset));
      break;
    case Pattern::kRainbow:
      color = wheel(static_cast<uint8_t>(phaseOf(ms, 6000) + offset));
      break;
  }
  return scale(scale(color, level), show.brightness);
}

}  // namespace pescadito
