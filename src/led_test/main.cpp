// Bench test for one light: cycles red/green/blue/white and prints the battery.
#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

#include "board.h"

using namespace pescadito;

Adafruit_NeoPixel strip(kStripLeds, kStripPin, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // don't stall when running without USB
  pinMode(kGatePin, OUTPUT);
  digitalWrite(kGatePin, HIGH);
  strip.begin();
  strip.setBrightness(kStripBrightness);
}

void loop() {
  static const struct {
    const char* name;
    uint32_t rgb;
  } kSteps[] = {{"rojo", 0xFF0000}, {"verde", 0x00FF00}, {"azul", 0x0000FF}, {"blanco", 0xFFFFFF}};
  static uint8_t i = 0;

  strip.fill(kSteps[i].rgb);
  strip.show();
  Serial.printf("%s | bateria: %.2f V\n", kSteps[i].name, batteryVolts());
  i = (i + 1) % 4;
  delay(1000);
}
