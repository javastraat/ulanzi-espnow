/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#pragma once
#include <Arduino.h>

void setupBuzzer();
void loopBuzzer();
void buzzerBeep();
void buzzerClick();
void buzzerPlay(uint16_t freq, uint16_t durationMs, uint8_t duty);
uint8_t buzzerVolToDuty(uint8_t vol);
