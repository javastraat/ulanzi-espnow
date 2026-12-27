/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#include <Arduino.h>
// web_server.cpp — FreeRTOS web task, OTA + mDNS setup, page routes, and
// static asset routes. API handlers are in web_handlers_*.cpp.
#include "web_server.h"
#include "globals.h"
#include "display.h"
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include "web/main.h"
#include "web/display.h"
#include "web/settings.h"
#include "web/info.h"
#include "web/espnow.h"
#include "web/pwa_icon.h"
#include "web_handlers_display.h"
#include "web_handlers_files.h"
#include "web_handlers_mqtt.h"
#include "web_handlers_system.h"
#include "web_handlers_espnow.h"
#include "web_handlers_wifi.h"
#include "web_handlers_backup.h"
#include "web/wifi.h"
#include "web/firmware.h"
#include "web/apps.h"

// ── Web + OTA task (Core 0) ───────────────────────────────────────────────────

static void webTaskFn(void*) {
  for (;;) {
    if (otaStarted) ArduinoOTA.handle();
    webServer.handleClient();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void initWebTask() {
  xTaskCreatePinnedToCore(webTaskFn, "webTask", 8192, nullptr, 1, nullptr, 0);
}

// ── Route registration ────────────────────────────────────────────────────────

static void setupWebServer() {
  // ── Pages ──────────────────────────────────────────────────────────────────

  webServer.on("/", HTTP_GET, []() {
    webServer.send_P(200, "text/html", PAGE_MAIN);
  });

  webServer.on("/live", HTTP_GET, []() {
    webServer.send_P(200, "text/html", PAGE_LIVE);
  });

  webServer.on("/display", HTTP_GET, []() {
    webServer.send_P(200, "text/html", PAGE_DISPLAY);
  });
  webServer.on("/apps", HTTP_GET, []() {
    webServer.send_P(200, "text/html", PAGE_APPS);
  });

  webServer.on("/settings", HTTP_GET, []() {
    webServer.send_P(200, "text/html", PAGE_SETTINGS);
  });

  webServer.on("/info", HTTP_GET, []() {
    webServer.send_P(200, "text/html", PAGE_INFO);
  });

  webServer.on("/mesh", HTTP_GET, []() {
    webServer.send_P(200, "text/html", PAGE_ESPNOW);
  });
  webServer.on("/espnow", HTTP_GET, []() {   // the old address, for bookmarks
    webServer.sendHeader("Location", "/mesh");
    webServer.send(302, "text/plain", "");
  });

  webServer.on("/wifi", HTTP_GET, []() {
    sendWifiPage();
  });

  webServer.on("/firmware", HTTP_GET, []() {
    sendFirmwarePage();
  });

  // ── Favicon / PWA assets ───────────────────────────────────────────────────

  webServer.on("/favicon.ico", []() {
    webServer.sendHeader("Cache-Control", "max-age=86400");
    webServer.send_P(200, "image/svg+xml", PWA_ICON_SVG);
  });

  webServer.on("/apple-touch-icon.png", []() {
    webServer.sendHeader("Cache-Control", "max-age=86400");
    webServer.send_P(200, "image/png",
      reinterpret_cast<const char*>(APPLE_TOUCH_ICON_PNG),
      APPLE_TOUCH_ICON_PNG_LEN);
  });

  webServer.on("/pwa-icon.svg", []() {
    webServer.sendHeader("Cache-Control", "max-age=86400");
    webServer.send_P(200, "image/svg+xml", PWA_ICON_SVG);
  });

  webServer.on("/manifest.json", []() {
    webServer.sendHeader("Cache-Control", "no-store");
    webServer.send_P(200, "application/manifest+json", PWA_MANIFEST);
  });

  // ── API handlers ───────────────────────────────────────────────────────────

  registerDisplayHandlers();
  registerFileHandlers();
  registerMqttHandlers();
  registerSystemHandlers();
  registerEspNowHandlers();
  registerWifiHandlers();
  registerBackupHandlers();

  webServer.begin();
  String ip = WiFi.isConnected() ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  LOG("[WEB] Started at http://%s/\n", ip.c_str());
}

// ── SoftAP-only web server (no OTA/mDNS) ─────────────────────────────────────

void setupWebAP() {
  // SoftAP mode: OTA and mDNS work fine for any device connected to the AP.
  // Reuse full setupOTA() — the web server, OTA and mDNS all work on the
  // 192.168.4.x subnet that the AP creates.
  setupOTA();
  LOG("[WEB] AP mode — connect to '%s' and go to http://%s/wifi\n",
    WiFi.softAPSSID().c_str(), WiFi.softAPIP().toString().c_str());
}

// ── OTA + mDNS setup ─────────────────────────────────────────────────────────

void setupOTA() {
  // Give the WiFi stack a moment to fully settle before starting mDNS.
  // Some ESP32 Arduino builds fail MDNS.begin() if called too quickly after
  // WL_CONNECTED, especially when WiFi.setSleep(false) was just applied.
  delay(1000);

  // Re-affirm hostname at the netif level (some builds need it post-connect
  // in addition to the pre-begin() call in receiver.cpp).
  WiFi.setHostname(mdnsName);

  // Start OTA first — ArduinoOTA.begin() may call MDNS.begin() internally
  // with the OTA hostname, which would override ours. Start OTA first, then
  // call MDNS.begin() after so our mdnsName always wins.
  ArduinoOTA.setHostname(mdnsName);
  ArduinoOTA.setPort(otaPort);
  if (strlen(otaPassword) > 0) ArduinoOTA.setPassword(otaPassword);
  if (!otaEnabled) {
    LOG("[OTA] Disabled via settings — skipping ArduinoOTA setup\n");
    setupWebServer();
    return;
  }
  ArduinoOTA.onStart([]() {
    LOG("[OTA] Start\n");
    otaInProgress = true;
    otaLastBarW   = -1;
    drawUpdate();
  });
  ArduinoOTA.onProgress([](unsigned int current, unsigned int total) {
    int barW = (total > 0) ? (int)((long)MATRIX_WIDTH * current / total) : 0;
    if (barW != otaLastBarW) { otaLastBarW = barW; drawProgress(barW); }
  });
  ArduinoOTA.onEnd([]() {
    LOG("\n[OTA] Done — rebooting\n");
    FastLED.clear(); FastLED.show();  // wipe progress bar residue immediately
    delay(100);
    drawDone();
    delay(1000);
    drawReboot();
    delay(1500);
    // otaInProgress stays true — ArduinoOTA calls ESP.restart() after this callback
  });
  ArduinoOTA.onError([](ota_error_t e) {
    LOG("[OTA] Error %u\n", e);
    otaInProgress = false;
    drawError();
    delay(3000);
    timeSynced = false;
  });
  ArduinoOTA.begin();
  otaStarted = true;
  LOG("[OTA] Ready — hostname: %s  port: 3232\n", mdnsName);

  // Start mDNS AFTER ArduinoOTA.begin() so our hostname wins over the OTA one.
  // Retry up to 3 times — MDNS.begin() occasionally fails on first attempt.
  for (int attempt = 1; attempt <= 3 && !mdnsStarted; attempt++) {
    mdnsStarted = MDNS.begin(mdnsName);
    if (!mdnsStarted) {
      LOG("[mDNS] Attempt %d failed, retrying...\n", attempt);
      delay(500);
    }
  }
  if (mdnsStarted) {
    MDNS.addService("http", "tcp", 80);
    LOG("[mDNS] Started: http://%s.local/\n", mdnsName);
    // Note: only one .local hostname is possible with this ESP-IDF version.
    // The Arduino IDE discovers OTA via _arduino._tcp service browsing and will
    // show "ulanzi-ota" in its port list — ping ulanzi-ota.local won't work.
  } else {
    LOG("[mDNS] Start FAILED after 3 attempts — device reachable by IP only\n");
  }
  setupWebServer();
}
