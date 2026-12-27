/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#pragma once
#include <Arduino.h>

// setupOTA() — called from receiver.cpp once WiFi connects.
// Initialises ArduinoOTA and starts the web server.
void setupOTA();

// setupWebAP() — called from receiver.cpp when no WiFi connects and SoftAP is started.
// Starts the web server only (no OTA/mDNS) so the user can configure WiFi at 192.168.4.1.
void setupWebAP();

// initWebTask() — called from setup() in ulanzi-espnow.ino.
// Starts the FreeRTOS task that drives ArduinoOTA.handle() + webServer.handleClient().
void initWebTask();
