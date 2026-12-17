// ESP-NOW setup shared by both firmwares.
#pragma once

#ifdef ARDUINO

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "protocol.h"

namespace pescadito {

constexpr uint8_t kBroadcast[ESP_NOW_ETH_ALEN] = {0xFF, 0xFF, 0xFF,
                                                  0xFF, 0xFF, 0xFF};

// Selects how the next messages are transmitted. Receiving always works for
// both modes.
inline esp_err_t setSendMode(RadioMode mode) {
  esp_now_rate_config_t config = {};
  if (mode == kLongRange) {
    config.phymode = WIFI_PHY_MODE_LR;
    config.rate = WIFI_PHY_RATE_LORA_250K;
  } else {
    config.phymode = WIFI_PHY_MODE_11B;
    config.rate = WIFI_PHY_RATE_1M_L;
  }
  return esp_now_set_peer_rate_config(kBroadcast, &config);
}

inline esp_err_t startRadio(esp_now_recv_cb_t onReceive, RadioMode sendMode) {
  // Keeps the access point running if the caller already started one.
  if (!WiFi.enableSTA(true)) return ESP_FAIL;

  // Without this the radio naps and misses broadcasts.
  esp_err_t err = esp_wifi_set_ps(WIFI_PS_NONE);
  if (err != ESP_OK) return err;
  err = esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G |
                                               WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR);
  if (err != ESP_OK) return err;
  err = esp_wifi_set_channel(kChannel, WIFI_SECOND_CHAN_NONE);
  if (err != ESP_OK) return err;
  err = esp_now_init();
  if (err != ESP_OK) return err;
  err = esp_now_register_recv_cb(onReceive);
  if (err != ESP_OK) return err;

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, kBroadcast, ESP_NOW_ETH_ALEN);
  peer.channel = kChannel;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  err = esp_now_add_peer(&peer);
  if (err != ESP_OK) return err;
  return setSendMode(sendMode);
}

// Keeps repeating the error, so it's visible whenever the monitor is opened.
[[noreturn]] inline void haltWithError(esp_err_t err) {
  for (;;) {
    Serial.printf("ERROR: no arrancó el radio: %s\n", esp_err_to_name(err));
    delay(2000);
  }
}

}  // namespace pescadito

#endif  // ARDUINO
