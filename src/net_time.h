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

// Where the time on the clock comes from
enum TimeSource : uint8_t { TIME_NONE, TIME_RTC, TIME_HOTSPOT, TIME_INTERNET };
extern TimeSource timeSource;

// Settings (NVS, namespace "ulanzi")
extern bool ntpEnabled;     // "ntp_en"     — take the time from the internet
extern char ntpServer[64];  // "ntp_server"
extern char timeZone[48];   // "tz"         — POSIX rule, summer time included

bool        validTimeServer(const char* s);
bool        validTimeZone(const char* s);
const char* timeSourceName();      // "none", "rtc", "hotspot", "internet"
long        internetTimeAge();     // seconds since the last answer, -1 = none yet
bool        internetTimeFresh();   // true = time messages from the hotspot are not needed

void setupTimeZone();              // before setupRTC()
void setupInternetTime();          // after the WiFi is set up
void loopTime();                   // Core 1: the clock chip shares the I2C bus with the other sensors

bool setLocalClock(struct tm& t);         // set the clock from local time; also fills in what t was missing
bool timeFromHotspot(struct tm& t);       // false = not used, the clock has internet time
void configureTime(bool enabled, const char* server, const char* zone);  // checked values, any task
void clearTime();                         // forget the time and stop the clock chip, any task
