/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#include <Arduino.h>
// filesystem.cpp — LittleFS initialisation.
#include "filesystem.h"
#include "globals.h"
#include <LittleFS.h>

void setupFilesystem() {
  if (!LittleFS.begin(true)) {    // true = format on first boot if empty
    LOG("[FS] LittleFS mount failed — filesystem unavailable\n");
    return;
  }
  fsAvailable = true;
  LOG("[FS] LittleFS mounted — %u KB total, %u KB used\n",
                LittleFS.totalBytes() / 1024,
                LittleFS.usedBytes()  / 1024);
}
