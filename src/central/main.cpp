// Central: broadcasts the color of every light and prints the lights' reports
// as CSV.
#include <Arduino.h>

#include "link_stats.h"
#include "protocol.h"
#include "radio.h"

using namespace pescadito;

namespace {

constexpr uint32_t kSilentAfterMs = 5 * kReportIntervalMs;
constexpr uint32_t kSendTimeoutMs = 30;
constexpr size_t kMaxTrackedLights = 8;

struct ReceivedReport {
  uint8_t mac[ESP_NOW_ETH_ALEN];
  Report report;
};

struct TrackedLight {
  uint8_t mac[ESP_NOW_ETH_ALEN];
  uint32_t lastHeardMs;
  bool silent;
};

QueueHandle_t reports;
SemaphoreHandle_t sendDone;

TrackedLight lights[kMaxTrackedLights];
size_t lightCount = 0;

RadioMode mode = kNormal;
uint32_t framesInBlock = 0;
uint32_t nextSeq[kModeCount] = {};
uint32_t nextFrameMs = 0;

void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (!isMessage<Report>(data, len, kReport)) return;
  ReceivedReport received;
  memcpy(received.mac, info->src_addr, sizeof(received.mac));
  memcpy(&received.report, data, sizeof(received.report));
  xQueueSend(reports, &received, 0);
}

void onSent(const esp_now_send_info_t*, esp_now_send_status_t) {
  xSemaphoreGive(sendDone);
}

// Color wheel: 0..255 goes red -> green -> blue -> red.
Rgb wheel(uint8_t pos) {
  if (pos < 85) return {uint8_t(255 - pos * 3), uint8_t(pos * 3), 0};
  if (pos < 170) {
    pos -= 85;
    return {0, uint8_t(255 - pos * 3), uint8_t(pos * 3)};
  }
  pos -= 170;
  return {uint8_t(pos * 3), 0, uint8_t(255 - pos * 3)};
}

void sendFrame() {
  // Change modes only between blocks, once the previous frame is on the air.
  if (framesInBlock == kFramesPerModeBlock) {
    framesInBlock = 0;
    mode = mode == kNormal ? kLongRange : kNormal;
    const esp_err_t err = setSendMode(mode);
    if (err != ESP_OK) {
      Serial.printf("ERROR: no cambió el modo de radio: %s\n", esp_err_to_name(err));
    }
  }

  Frame frame;
  frame.header = makeHeader(kFrame);
  frame.mode = mode;
  frame.seq = nextSeq[mode]++;
  const uint8_t base = millis() / 40;
  for (uint8_t i = 0; i < kLightCount; i++) {
    frame.colors[i] = wheel(base + i * 256 / kLightCount);
  }
  framesInBlock++;

  xSemaphoreTake(sendDone, 0);
  const esp_err_t err =
      esp_now_send(kBroadcast, reinterpret_cast<const uint8_t*>(&frame), sizeof(frame));
  if (err != ESP_OK) {
    Serial.printf("ERROR: no se envió: %s\n", esp_err_to_name(err));
    return;
  }
  xSemaphoreTake(sendDone, pdMS_TO_TICKS(kSendTimeoutMs));
}

void trackLight(const uint8_t* mac) {
  for (size_t i = 0; i < lightCount; i++) {
    if (memcmp(lights[i].mac, mac, ESP_NOW_ETH_ALEN) == 0) {
      lights[i].lastHeardMs = millis();
      lights[i].silent = false;
      return;
    }
  }
  if (lightCount == kMaxTrackedLights) return;
  memcpy(lights[lightCount].mac, mac, ESP_NOW_ETH_ALEN);
  lights[lightCount].lastHeardMs = millis();
  lights[lightCount].silent = false;
  lightCount++;
}

void printReport(const ReceivedReport& received) {
  static const char* const kModeNames[kModeCount] = {"normal", "LR"};
  for (uint8_t m = 0; m < kModeCount; m++) {
    const ModeReport& r = received.report.modes[m];
    Serial.printf("%lu,%02X%02X%02X,%s,%u,%u,%u,%d\n", millis() / 1000, received.mac[3],
                  received.mac[4], received.mac[5], kModeNames[m], r.received, r.expected,
                  lossPercent(r.received, r.expected), r.rssi);
  }
}

void warnAboutSilentLights() {
  for (size_t i = 0; i < lightCount; i++) {
    TrackedLight& light = lights[i];
    if (light.silent || millis() - light.lastHeardMs < kSilentAfterMs) continue;
    light.silent = true;
    Serial.printf("# %lu s: sin reportes de la luz %02X%02X%02X\n", millis() / 1000,
                  light.mac[3], light.mac[4], light.mac[5]);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  reports = xQueueCreate(16, sizeof(ReceivedReport));
  sendDone = xSemaphoreCreateBinary();

  esp_err_t err = startRadio(onReceive, mode);
  if (err == ESP_OK) err = esp_now_register_send_cb(onSent);
  if (err != ESP_OK) haltWithError(err);

  Serial.println("# Central lista. Esperando luces...");
  Serial.println("segundos,luz,modo,recibidos,esperados,perdida_%,rssi_dbm");
  nextFrameMs = millis();
}

void loop() {
  if (static_cast<int32_t>(millis() - nextFrameMs) >= 0) {
    nextFrameMs += kFrameIntervalMs;
    sendFrame();
  }

  ReceivedReport received;
  while (xQueueReceive(reports, &received, 0) == pdTRUE) {
    trackLight(received.mac);
    printReport(received);
  }
  warnAboutSilentLights();
  delay(1);
}
