// Central: broadcasts the color of every light, hosts the control page on its own
// WiFi network and prints the lights' reports as CSV.
#include <Arduino.h>
#include <WebServer.h>

#include "link_stats.h"
#include "page.h"
#include "patterns.h"
#include "protocol.h"
#include "radio.h"

using namespace pescadito;

namespace {

constexpr uint32_t kSilentAfterMs = 5 * kReportIntervalMs;
constexpr uint32_t kSendTimeoutMs = 30;
constexpr size_t kMaxTrackedLights = 8;

constexpr char kWifiName[] = "Pescadito";
constexpr char kWifiPassword[] = "pescadito47";  // demo only, this repo is public

struct NamedColor {
  const char* name;
  Rgb color;
};

constexpr NamedColor kColors[] = {
    {"rojo", {255, 0, 0}},    {"amarillo", {255, 160, 0}},
    {"verde", {0, 255, 0}},   {"cian", {0, 255, 255}},
    {"azul", {0, 0, 255}},    {"magenta", {255, 0, 255}},
    {"blanco", {255, 255, 255}},
};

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

WebServer server(80);

portMUX_TYPE showLock = portMUX_INITIALIZER_UNLOCKED;
Show show = {Pattern::kRainbow, {0, 0, 255}, 255};
uint32_t showStartMs = 0;

Show currentShow(uint32_t* elapsedMs);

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
  uint32_t elapsed;
  const Show current = currentShow(&elapsed);
  for (uint8_t i = 0; i < kLightCount; i++) {
    frame.colors[i] = lightColor(current, i, elapsed);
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

// Runs on its own so a slow phone can't make the lights stutter.
void sendTask(void*) {
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    sendFrame();
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(kFrameIntervalMs));
  }
}

void setShow(const Show& next) {
  portENTER_CRITICAL(&showLock);
  show = next;
  showStartMs = millis();
  portEXIT_CRITICAL(&showLock);
}

Show currentShow(uint32_t* elapsedMs) {
  portENTER_CRITICAL(&showLock);
  const Show copy = show;
  *elapsedMs = millis() - showStartMs;
  portEXIT_CRITICAL(&showLock);
  return copy;
}

const char* patternName(Pattern pattern) {
  for (const PatternName& p : kPatterns) {
    if (p.pattern == pattern) return p.name;
  }
  return "";
}

bool findPattern(const char* name, Pattern* out) {
  for (const PatternName& p : kPatterns) {
    if (strcasecmp(name, p.name) != 0) continue;
    *out = p.pattern;
    return true;
  }
  return false;
}

// The monitor accepts the same patterns and colors as the page.
void runCommand(const char* command) {
  uint32_t elapsed;
  Show next = currentShow(&elapsed);
  bool known = findPattern(command, &next.pattern);
  for (const NamedColor& c : kColors) {
    if (strcasecmp(command, c.name) != 0) continue;
    next.color = c.color;
    if (next.pattern == Pattern::kRainbow) next.pattern = Pattern::kSolid;
    known = true;
  }
  if (!known) {
    Serial.printf("# No conozco \"%s\". Escribe un color (rojo) o un patron (onda)\n", command);
    return;
  }
  setShow(next);
  Serial.printf("# Mostrando: %s #%02X%02X%02X\n", patternName(next.pattern),
                next.color.r, next.color.g, next.color.b);
}

void readCommands() {
  static char line[16];
  static size_t length = 0;
  while (Serial.available() > 0) {
    const char c = Serial.read();
    if (c == '\r' || c == '\n') {
      line[length] = '\0';
      if (length > 0) runCommand(line);
      length = 0;
    } else if (length < sizeof(line) - 1) {
      line[length++] = c;
    }
  }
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

bool parseColor(const String& text, Rgb* out) {
  if (text.length() != 6) return false;
  for (const char c : text) {
    if (!isxdigit(static_cast<unsigned char>(c))) return false;
  }
  const uint32_t value = strtoul(text.c_str(), nullptr, 16);
  *out = {uint8_t(value >> 16), uint8_t(value >> 8), uint8_t(value)};
  return true;
}

void handleShow() {
  Show next;
  const long brightness = server.arg("brightness").toInt();
  if (!findPattern(server.arg("pattern").c_str(), &next.pattern) ||
      !parseColor(server.arg("color"), &next.color) || brightness < 1 || brightness > 255) {
    server.send(400, "text/plain", "Datos invalidos");
    return;
  }
  next.brightness = static_cast<uint8_t>(brightness);

  // Keep the rhythm going when only the color or brightness changes.
  uint32_t elapsed;
  if (currentShow(&elapsed).pattern == next.pattern) {
    portENTER_CRITICAL(&showLock);
    show = next;
    portEXIT_CRITICAL(&showLock);
  } else {
    setShow(next);
  }
  server.send(204);
}

void handleState() {
  uint32_t elapsed;
  const Show current = currentShow(&elapsed);
  size_t connected = 0;
  for (size_t i = 0; i < lightCount; i++) connected += lights[i].silent ? 0 : 1;

  char colors[kLightCount * 6 + 1];
  for (uint8_t i = 0; i < kLightCount; i++) {
    const Rgb c = lightColor(current, i, elapsed);
    snprintf(colors + i * 6, 7, "%02x%02x%02x", c.r, c.g, c.b);
  }
  char json[sizeof(colors) + 128];
  snprintf(json, sizeof(json),
           "{\"lights\":%u,\"pattern\":\"%s\",\"color\":\"%02x%02x%02x\","
           "\"brightness\":%u,\"colors\":\"%s\"}",
           static_cast<unsigned>(connected), patternName(current.pattern), current.color.r,
           current.color.g, current.color.b, current.brightness, colors);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  reports = xQueueCreate(16, sizeof(ReceivedReport));
  sendDone = xSemaphoreCreateBinary();

  // Same channel as ESP-NOW: the ESP32 has a single radio.
  if (!WiFi.softAP(kWifiName, kWifiPassword, kChannel)) haltWithError(ESP_FAIL);
  esp_err_t err = startRadio(onReceive, mode);
  if (err == ESP_OK) err = esp_now_register_send_cb(onSent);
  if (err != ESP_OK) haltWithError(err);

  Serial.println("# Central lista. Esperando luces...");
  Serial.printf("# WiFi: %s  clave: %s  pagina: http://%s\n", kWifiName, kWifiPassword,
                WiFi.softAPIP().toString().c_str());
  Serial.println("segundos,luz,modo,recibidos,esperados,perdida_%,rssi_dbm");

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", kPage); });
  server.on("/api/show", HTTP_POST, handleShow);
  server.on("/api/state", HTTP_GET, handleState);
  server.onNotFound([] { server.send(404, "text/plain", "No existe"); });
  server.begin();

  xTaskCreatePinnedToCore(sendTask, "send", 4096, nullptr, 3, nullptr, 1);
}

void loop() {
  server.handleClient();
  readCommands();

  ReceivedReport received;
  while (xQueueReceive(reports, &received, 0) == pdTRUE) {
    trackLight(received.mac);
    printReport(received);
  }
  warnAboutSilentLights();
  delay(1);
}
