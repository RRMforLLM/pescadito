// Bench test for one LED strip: lights each LED in turn, then all of them in
// red, green, blue and white. Doesn't use the radio.
#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

namespace {

constexpr uint16_t kLedCount = 8;
constexpr uint8_t kLevel = 20;  // of 255, dim enough for USB power

Adafruit_NeoPixel strip(kLedCount, STRIP_PIN, NEO_GRB + NEO_KHZ800);

void showAll(const char* name, uint8_t r, uint8_t g, uint8_t b) {
  Serial.printf("Todos: %s\n", name);
  strip.fill(strip.Color(r, g, b));
  strip.show();
  delay(2000);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  strip.begin();
  strip.clear();
  strip.show();
}

void loop() {
  Serial.printf("Prueba de tira: %u LEDs en GPIO%d\n", kLedCount, STRIP_PIN);
  for (uint16_t i = 0; i < kLedCount; i++) {
    strip.clear();
    strip.setPixelColor(i, strip.Color(kLevel, kLevel, kLevel));
    strip.show();
    delay(300);
  }
  showAll("rojo", kLevel, 0, 0);
  showAll("verde", 0, kLevel, 0);
  showAll("azul", 0, 0, kLevel);
  showAll("blanco", kLevel, kLevel, kLevel);
}
