/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#pragma once
#include <Arduino.h>

#define BTN_LONGPRESS_MS 600   // hold duration to trigger long press

void loopButtons();
void triggerButton(int i, bool longPress);  // 0=left, 1=middle, 2=right
void queueButtonPress(int i, bool longPress);  // thread-safe button press from web handler
