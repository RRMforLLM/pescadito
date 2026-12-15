// Wiring of one light (ESP32-C3 SuperMini). GPIO2, 8 and 9 are boot pins.
#pragma once

#ifdef ARDUINO

#include <Arduino.h>

namespace pescadito {

constexpr uint8_t kStripPin = 10;    // through 330 ohm to DI
constexpr uint8_t kGatePin = 3;      // IRLZ44N gate: HIGH connects the strip's GND
constexpr uint8_t kBatteryPin = 4;   // middle of the 100k/100k divider
constexpr uint8_t kStripLeds = 8;
constexpr uint8_t kStripBrightness = 40;  // 0..255

// Real resistors are off by a few percent: set to multimeter volts / printed volts.
constexpr float kBatteryCalibration = 1.0f;

inline float batteryVolts() {
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(kBatteryPin);
  return mv / 16 * 2 / 1000.0f * kBatteryCalibration;
}

}  // namespace pescadito

#endif  // ARDUINO
