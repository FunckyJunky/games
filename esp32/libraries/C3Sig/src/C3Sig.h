// C3Sig: the radio link between the two ESP32-C3 OLED boards, straight board to board (ESP-NOW, broadcast:
// no pairing, no router in between; both boards are on the same WiFi, so on the same radio channel).
//   board 2 (esp32/C3Signal) -> every 50 ms a SigPing: its count, the button it pressed, what it hears of board 1
//   board 1 (esp32/C3Fire)   -> measures how strong each ping arrives (RSSI), the fire burns with it,
//                               and answers with a SigPong: that signal strength and how the fire burns
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#define SIG_PING_MAGIC 0x50533343u                       // "C3SP"
#define SIG_PONG_MAGIC 0x46533343u                       // "C3SF"
enum { SIG_CMD_NONE = 0, SIG_CMD_LOG = 1, SIG_CMD_POKE = 2 };

struct __attribute__((packed)) SigPing {
  uint32_t magic;
  uint16_t seq;
  uint8_t cmdSeq, cmd;                                   // a button press: cmd, sent a few times with the same cmdSeq
  int8_t hear;                                           // how strong board 1's answers arrive here (dBm, 0 = none)
};
struct __attribute__((packed)) SigPong {
  uint32_t magic;
  uint16_t seq;                                          // the ping it answers
  int8_t rssi;                                           // how strong board 2 arrives at board 1 (dBm, smoothed)
  uint8_t power;                                         // what that does to the fire, 0-100
  uint8_t fuel, lit, scene;
};

// signal strength -> 0..1: -88 dBm (far, through walls) is nothing, -38 dBm (right next to it) is everything
static inline float sigPower(float rssi) {
  float p = (rssi + 88.f) / 50.f;
  return p < 0.f ? 0.f : (p > 1.f ? 1.f : p);
}

static const uint8_t SIG_BCAST[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
// The radio must stay awake: in power save it only listens at the router's beacons and misses nearly every ping.
// WiFi.setSleep(false), not only esp_wifi_set_ps(): the core puts its own setting back when the WiFi (re)starts.
static inline void sigAwake() {
  if (WiFi.getSleep() != WIFI_PS_NONE) WiFi.setSleep(false);
  wifi_ps_type_t ps;
  if (esp_wifi_get_ps(&ps) == ESP_OK && ps != WIFI_PS_NONE) esp_wifi_set_ps(WIFI_PS_NONE);
}
// the radio channel now (both boards must be on the same one: the same WiFi)
static inline uint8_t sigChannel() {
  uint8_t ch = 0;
  wifi_second_chan_t sc;
  esp_wifi_get_channel(&ch, &sc);
  return ch;
}
// ESP-NOW on: after ErrorLink::begin() (the WiFi is started).
static inline bool sigRadioBegin(esp_now_recv_cb_t onRecv) {
  sigAwake();
  if (esp_now_init() != ESP_OK) return false;
  esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t p = {};
  memcpy(p.peer_addr, SIG_BCAST, 6);
  p.channel = 0;                                         // the channel the WiFi is on
  p.ifidx = WIFI_IF_STA;
  p.encrypt = false;
  return esp_now_add_peer(&p) == ESP_OK || esp_now_is_peer_exist(SIG_BCAST);
}
static inline bool sigSend(const void *d, size_t n) { return esp_now_send(SIG_BCAST, (const uint8_t *)d, n) == ESP_OK; }
