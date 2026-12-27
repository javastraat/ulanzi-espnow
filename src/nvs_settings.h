/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#pragma once
#include <Arduino.h>

void loadSettings();
void saveSettings();

// WiFi multi-slot + AP settings (separate NVS namespace "wifi")
void loadWifiSlots();
void saveWifiSlot(int slot, const String& label, const String& ssid, const String& pass);
void resetWifiSlot(int slot);
void saveWifiApSettings();
void resetWifiApSettings();

// ArduinoOTA settings (separate save so callers don't have to save everything)
void saveOtaSettings();
void resetOtaSettings();
