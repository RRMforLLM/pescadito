// Light: shows the color sent by the central on the LED strip, link quality on
// the onboard LED, and reports back every couple of seconds.
#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

#include "link_stats.h"
#include "protocol.h"
#include "radio.h"

using namespace pescadito;

namespace {

constexpr uint8_t kLedPin = 8;  // onboard blue LED, on when LOW
constexpr uint8_t kGoodLossPercent = 10;
constexpr uint8_t kLightIndex = 0;  // which of the 47 colors this light uses

// On the bench each LED stands for a different light, spread around the fish, so
// a single strip shows how patterns move. In the box all LEDs match.
#ifdef STRIP_SHOWS_FISH
constexpr bool kStripShowsFish = true;
#else
constexpr bool kStripShowsFish = false;
#endif

// 8.5 dBm, in quarter-dBm units. At full power the SuperMini garbles its own
// signal: in a bench test the central got 0% of the replies, versus 100% here.
constexpr int8_t kTxPower = 34;

constexpr uint8_t kStripPowerPin = 3;  // MOSFET gate in the light box
constexpr uint16_t kLedCount = 8;
constexpr uint8_t kBrightness = 40;  // of 255, low enough for USB power

enum class Link { kNone, kPartial, kGood };

portMUX_TYPE statsLock = portMUX_INITIALIZER_UNLOCKED;
LinkStats stats[kModeCount];
Rgb colors[kLightCount] = {};

Link link = Link::kNone;
uint32_t lastReportMs = 0;

Adafruit_NeoPixel strip(kLedCount, STRIP_PIN, NEO_GRB + NEO_KHZ800);

void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (!isMessage<Frame>(data, len, kFrame)) return;
  Frame frame;
  memcpy(&frame, data, sizeof(frame));
  if (frame.mode >= kModeCount) return;

  portENTER_CRITICAL(&statsLock);
  stats[frame.mode].onFrame(frame.seq, info->rx_ctrl->rssi);
  memcpy(colors, frame.colors, sizeof(colors));
  portEXIT_CRITICAL(&statsLock);
}

Link classify(const LinkWindow (&windows)[kModeCount]) {
  uint8_t good = 0;
  for (const LinkWindow& w : windows) {
    if (lossPercent(w.received, w.expected) <= kGoodLossPercent) good++;
  }
  if (good == kModeCount) return Link::kGood;
  return good > 0 ? Link::kPartial : Link::kNone;
}

void report() {
  LinkWindow windows[kModeCount];
  portENTER_CRITICAL(&statsLock);
  for (uint8_t m = 0; m < kModeCount; m++) windows[m] = stats[m].take();
  const Rgb current = colors[kLightIndex];
  portEXIT_CRITICAL(&statsLock);

  link = classify(windows);

  Report message;
  message.header = makeHeader(kReport);
  for (uint8_t m = 0; m < kModeCount; m++) {
    message.modes[m] = {windows[m].received, windows[m].expected, windows[m].rssi};
  }
  const esp_err_t err = esp_now_send(
      kBroadcast, reinterpret_cast<const uint8_t*>(&message), sizeof(message));
  if (err != ESP_OK) Serial.printf("ERROR: no se envió: %s\n", esp_err_to_name(err));

  Serial.printf("normal: %u%% perdida, %d dBm | LR: %u%% perdida, %d dBm | color #%02X%02X%02X\n",
                lossPercent(windows[kNormal].received, windows[kNormal].expected),
                windows[kNormal].rssi,
                lossPercent(windows[kLongRange].received, windows[kLongRange].expected),
                windows[kLongRange].rssi, current.r, current.g, current.b);
}

// Without signal the strip keeps its last colors.
void updateStrip() {
  static Rgb shown[kLedCount] = {};
  Rgb next[kLedCount];
  portENTER_CRITICAL(&statsLock);
  for (uint16_t i = 0; i < kLedCount; i++) {
    next[i] = colors[kStripShowsFish ? i * kLightCount / kLedCount : kLightIndex];
  }
  portEXIT_CRITICAL(&statsLock);

  if (memcmp(next, shown, sizeof(shown)) == 0) return;
  memcpy(shown, next, sizeof(shown));
  for (uint16_t i = 0; i < kLedCount; i++) {
    strip.setPixelColor(i, next[i].r, next[i].g, next[i].b);
  }
  strip.show();
}

// Solid: both modes good. Blinking: only one is. Short flash: neither.
void updateLed() {
  const uint32_t now = millis();
  bool on = false;
  switch (link) {
    case Link::kGood:
      on = true;
      break;
    case Link::kPartial:
      on = now % 500 < 250;
      break;
    case Link::kNone:
      on = now % 2000 < 60;
      break;
  }
  digitalWrite(kLedPin, on ? LOW : HIGH);
}

}  // namespace

void setup() {
  pinMode(kLedPin, OUTPUT);
  digitalWrite(kLedPin, HIGH);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // don't stall when running from a power bank

  pinMode(kStripPowerPin, OUTPUT);
  digitalWrite(kStripPowerPin, HIGH);
  strip.begin();
  strip.setBrightness(kBrightness);
  strip.show();

  // Reports use long range so they arrive from as far away as possible.
  esp_err_t err = startRadio(onReceive, kLongRange);
  if (err == ESP_OK) err = esp_wifi_set_max_tx_power(kTxPower);
  if (err != ESP_OK) haltWithError(err);

  Serial.printf("Luz lista. MAC %s\n", WiFi.macAddress().c_str());
  lastReportMs = millis();
}

void loop() {
  if (millis() - lastReportMs >= kReportIntervalMs) {
    lastReportMs += kReportIntervalMs;
    report();
  }
  updateStrip();
  updateLed();
  delay(5);
}
