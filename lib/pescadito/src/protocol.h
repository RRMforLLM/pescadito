// Messages exchanged between the central and the lights. Both firmwares include
// this file, so bump kVersion and reflash every board when a struct changes.
#pragma once

#include <stdint.h>

namespace pescadito {

constexpr uint8_t kMagic = 0xF5;
constexpr uint8_t kVersion = 1;

// Must match on both sides. Once the central joins a WiFi network, this has to
// be the router's channel, because the ESP32 has a single radio.
constexpr uint8_t kChannel = 1;

constexpr uint8_t kLightCount = 47;
constexpr uint32_t kFrameIntervalMs = 50;  // 20 frames per second

// The central alternates radio modes so one walk measures both.
constexpr uint32_t kFramesPerModeBlock = 20;  // 1 s per mode
constexpr uint32_t kReportIntervalMs =
    2 * kFramesPerModeBlock * kFrameIntervalMs;  // one block of each mode

enum RadioMode : uint8_t { kNormal = 0, kLongRange = 1, kModeCount = 2 };

enum MessageType : uint8_t { kFrame = 1, kReport = 2 };

struct __attribute__((packed)) Header {
  uint8_t magic;
  uint8_t version;
  uint8_t type;
};

struct __attribute__((packed)) Rgb {
  uint8_t r, g, b;
};

// Central -> every light
struct __attribute__((packed)) Frame {
  Header header;
  uint8_t mode;  // RadioMode this frame was sent with
  uint32_t seq;  // counts separately for each mode
  Rgb colors[kLightCount];
};

struct __attribute__((packed)) ModeReport {
  uint16_t received;
  uint16_t expected;
  int8_t rssi;  // average dBm, 0 when nothing was received
};

// Light -> central: how well it heard the last kReportIntervalMs
struct __attribute__((packed)) Report {
  Header header;
  ModeReport modes[kModeCount];
};

static_assert(sizeof(Frame) <= 250, "ESP-NOW v1 messages hold 250 bytes");

inline Header makeHeader(MessageType type) { return {kMagic, kVersion, type}; }

// True when the bytes are a message of type T from our own firmware.
template <typename T>
bool isMessage(const uint8_t* data, int len, MessageType type) {
  return len == static_cast<int>(sizeof(T)) && data[0] == kMagic &&
         data[1] == kVersion && data[2] == type;
}

}  // namespace pescadito
