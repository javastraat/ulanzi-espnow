/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#include <Arduino.h>
// improv_wifi.cpp — WiFi setup over USB, see improv_wifi.h.
//
// Packet, both ways: "IMPROV" | version 1 | type | length | data | checksum (sum of all bytes before it).
// A new network is tried first and only saved when it works. The clock then restarts, so that everything
// starts on the new network, and reports the result after that: the browser waits 45 seconds for it.
#include "improv_wifi.h"
#include "globals.h"
#include "nvs_settings.h"
#include <WiFi.h>
#include <initializer_list>

namespace {

enum : uint8_t { TYPE_STATE = 1, TYPE_ERROR = 2, TYPE_COMMAND = 3, TYPE_RESULT = 4 };
enum : uint8_t { STATE_READY = 2, STATE_CONNECTING = 3, STATE_CONNECTED = 4 };
enum : uint8_t { ERROR_BAD_COMMAND = 1, ERROR_UNKNOWN_COMMAND = 2, ERROR_NO_CONNECTION = 3 };
enum : uint8_t { CMD_SET_WIFI = 1, CMD_GET_STATE = 2, CMD_GET_INFO = 3, CMD_GET_NETWORKS = 4 };

constexpr char     HEADER[]           = "IMPROV\x01";   // with the version
constexpr size_t   HEADER_LEN         = 7;
constexpr size_t   START_LEN          = HEADER_LEN + 2; // + type and length
constexpr uint32_t CONNECT_TIMEOUT_MS = 20000;
constexpr uint32_t SCAN_TIMEOUT_MS    = 15000;
constexpr int      MAX_NETWORKS       = 20;

uint8_t rx[128];        // the longest command, network and password, is 110 bytes
size_t  rxLen = 0;

enum { IDLE, SCANNING, CONNECTING } job = IDLE;
uint32_t jobStart = 0;
String   newSsid, newPass, oldSsid, oldPass;

// Survives the restart after a new network was saved
constexpr uint32_t      REPORT_AFTER_RESTART = 0x57494649;
RTC_NOINIT_ATTR uint32_t reportAfterRestart;

void sendPacket(uint8_t type, const uint8_t* data, uint8_t len) {
  uint8_t buf[1 + START_LEN + 255 + 2];
  size_t n = 0;
  buf[n++] = '\n';      // the log may have left half a line; the browser only sees packets at the start of one
  memcpy(buf + n, HEADER, HEADER_LEN); n += HEADER_LEN;
  buf[n++] = type;
  buf[n++] = len;
  memcpy(buf + n, data, len); n += len;
  uint8_t sum = 0;
  for (size_t i = 1; i < n; i++) sum += buf[i];
  buf[n++] = sum;
  buf[n++] = '\n';
  Serial.write(buf, n); // in one go, so that log lines of other tasks don't end up inside
}

void sendState(uint8_t state) { sendPacket(TYPE_STATE, &state, 1); }
void sendError(uint8_t error) { sendPacket(TYPE_ERROR, &error, 1); }

// Result: command | length | (length | text)...
void sendResult(uint8_t command, std::initializer_list<String> texts) {
  uint8_t data[255];
  size_t n = 2;
  for (const String& s : texts) {
    size_t len = min((size_t)s.length(), sizeof(data) - n - 1);
    data[n++] = len;
    memcpy(data + n, s.c_str(), len); n += len;
    if (n >= sizeof(data) - 1) break;
  }
  data[0] = command;
  data[1] = n - 2;
  sendPacket(TYPE_RESULT, data, n);
}

bool   connected() { return WiFi.status() == WL_CONNECTED; }
String address()   { return "http://" + WiFi.localIP().toString() + "/"; }

// The web flasher updates without erasing when this is the name in its manifest (docs/manifest_*.json).
// The sizes have their own name because their flash layouts differ.
const char* firmwareName() {
  return ESP.getFlashChipSize() <= 4 * 1024 * 1024 ? "Ulanzi UniversalMesh (4 MB)" : "Ulanzi UniversalMesh (8 MB)";
}

// First in the list, as the network to use. What was there moves to the place that is free.
void saveNetwork(const String& ssid, const String& pass) {
  int slot = -1;
  for (int i = 0; i < WIFI_SLOT_COUNT && slot < 0; i++) if (wifiSlotSsid[i] == ssid) slot = i;
  for (int i = 0; i < WIFI_SLOT_COUNT && slot < 0; i++) if (wifiSlotSsid[i].length() == 0) slot = i;
  if (slot < 0) slot = WIFI_SLOT_COUNT - 1;
  String label = wifiSlotSsid[slot] == ssid ? wifiSlotLabel[slot] : String("Home");
  if (slot > 0) saveWifiSlot(slot, wifiSlotLabel[0], wifiSlotSsid[0], wifiSlotPass[0]);
  saveWifiSlot(0, label, ssid, pass);
}

void startConnecting(const uint8_t* p, uint8_t len) {
  // network length | network | password length | password
  uint8_t ssidLen = len ? p[0] : 0;
  if (ssidLen < 1 || ssidLen > 32 || len < ssidLen + 2) { sendError(ERROR_BAD_COMMAND); return; }
  uint8_t passLen = p[1 + ssidLen];
  if (passLen > 64 || len < ssidLen + 2 + passLen) { sendError(ERROR_BAD_COMMAND); return; }

  if (job != CONNECTING) {   // to go back to when the new one doesn't work
    oldSsid = connected() ? WiFi.SSID() : String();
    oldPass = connected() ? WiFi.psk()  : String();
  }
  newSsid = String((const char*)p + 1, ssidLen);
  newPass = String((const char*)p + 2 + ssidLen, passLen);
  LOG("[WiFi] New network over USB: %s\n", newSsid.c_str());
  WiFi.scanDelete();
  WiFi.disconnect();
  WiFi.begin(newSsid.c_str(), newPass.c_str());
  job = CONNECTING;
  jobStart = millis();
  sendState(STATE_CONNECTING);
}

void handleCommand(const uint8_t* data, uint8_t len) {
  if (len < 2 || data[1] != len - 2) { sendError(ERROR_BAD_COMMAND); return; }
  switch (data[0]) {
    case CMD_SET_WIFI:
      startConnecting(data + 2, data[1]);
      break;
    case CMD_GET_STATE:
      if (job == CONNECTING) sendState(STATE_CONNECTING);
      else if (!connected()) sendState(STATE_READY);
      else { sendState(STATE_CONNECTED); sendResult(CMD_GET_STATE, { address() }); }
      break;
    case CMD_GET_INFO:
      sendResult(CMD_GET_INFO, { firmwareName(), FIRMWARE_VERSION, "ESP32", mdnsName });
      break;
    case CMD_GET_NETWORKS:
      if (job == CONNECTING) { sendResult(CMD_GET_NETWORKS, {}); break; }
      WiFi.scanNetworks(true);   // in the background
      job = SCANNING;
      jobStart = millis();
      break;
    default:
      sendError(ERROR_UNKNOWN_COMMAND);
  }
}

void receive(uint8_t c) {
  static uint32_t lastByte = 0;
  if (millis() - lastByte > 800) rxLen = 0;   // the rest of a half packet isn't coming anymore
  lastByte = millis();
  if (rxLen < HEADER_LEN && c != (uint8_t)HEADER[rxLen]) rxLen = 0;
  if (rxLen == 0 && c != (uint8_t)HEADER[0]) return;
  rx[rxLen++] = c;
  if (rxLen < START_LEN) return;
  size_t total = START_LEN + rx[START_LEN - 1] + 1;
  if (total > sizeof(rx)) { rxLen = 0; return; }
  if (rxLen < total) return;
  rxLen = 0;
  uint8_t sum = 0;
  for (size_t i = 0; i < total - 1; i++) sum += rx[i];
  // A damaged packet gets no answer: the browser asks again, but gives up after an error
  if (sum == rx[total - 1] && rx[HEADER_LEN] == TYPE_COMMAND) handleCommand(rx + START_LEN, rx[START_LEN - 1]);
}

// One result per network, then an empty one
void sendNetworks(int count) {
  int sent = 0;
  for (int i = 0; i < count && sent < MAX_NETWORKS; i++) {   // strongest first
    String ssid = WiFi.SSID(i);
    bool skip = ssid.length() == 0;
    for (int j = 0; j < i && !skip; j++) skip = WiFi.SSID(j) == ssid;
    if (skip) continue;
    sendResult(CMD_GET_NETWORKS, { ssid, String(WiFi.RSSI(i)), WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "NO" : "YES" });
    sent++;
  }
  sendResult(CMD_GET_NETWORKS, {});
  WiFi.scanDelete();
}

} // namespace

void improvLoop() {
  if (otaInProgress) return;

  if (reportAfterRestart == REPORT_AFTER_RESTART) {
    if (connected()) { sendState(STATE_CONNECTED); sendResult(CMD_SET_WIFI, { address() }); }
    else             { sendError(ERROR_NO_CONNECTION); sendState(STATE_READY); }
  }
  reportAfterRestart = 0;

  while (Serial.available() > 0) receive(Serial.read());

  if (job == SCANNING) {
    int count = WiFi.scanComplete();
    if (count == WIFI_SCAN_RUNNING && millis() - jobStart < SCAN_TIMEOUT_MS) return;
    job = IDLE;
    sendNetworks(count);
  } else if (job == CONNECTING) {
    if (connected() && WiFi.SSID() == newSsid) {
      LOG("[WiFi] Connected, saved — restarting\n");
      saveNetwork(newSsid, newPass);
      reportAfterRestart = REPORT_AFTER_RESTART;
      delay(100);
      ESP.restart();
    } else if (millis() - jobStart >= CONNECT_TIMEOUT_MS) {
      LOG("[WiFi] No connection with %s, not saved\n", newSsid.c_str());
      job = IDLE;
      WiFi.disconnect();
      if (oldSsid.length()) WiFi.begin(oldSsid.c_str(), oldPass.c_str());
      sendError(ERROR_NO_CONNECTION);
      sendState(STATE_READY);
    }
  }
}
