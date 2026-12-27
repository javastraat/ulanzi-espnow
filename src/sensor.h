/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#pragma once
#include <Arduino.h>
#include <time.h>

void setupRTC();
void setupSHT31();
void loopSHT31();
bool ds1307Read(struct tm& t);
void ds1307Write(const struct tm& t);
void ds1307Stop();
