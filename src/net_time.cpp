/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#include <Arduino.h>
// net_time.cpp — time zone, internet time (SNTP) and keeping the clock chip up to date.
//
// The system clock runs on UTC, the clock chip (DS1307) holds local time.
// Order: internet, then time messages from the hotspot, then the clock chip after a restart.
#include "net_time.h"
#include "globals.h"
#include "sensor.h"
#include <WiFi.h>
#include <esp_sntp.h>
#include <esp_timer.h>
#include <sys/time.h>

// The clock asks for the time every 3 hours. Two missed answers and the hotspot's messages count again.
#define INTERNET_TIME_FRESH_SEC (7UL * 3600UL)

TimeSource timeSource     = TIME_NONE;
bool       ntpEnabled     = true;
char       ntpServer[64]  = TIME_SERVER_DEFAULT;
char       timeZone[48]   = TIME_ZONE_DEFAULT;

static TaskHandle_t      _task      = nullptr;
static portMUX_TYPE      _mux       = portMUX_INITIALIZER_UNLOCKED;
static char              _sntpServer[64];     // the SNTP client keeps a pointer to this
static volatile bool     _restart   = false;  // network lost or settings changed: stop, then start again
static volatile bool     _answer    = false;  // set by the SNTP client, handled in loopTime()
static volatile bool     _clear     = false;
static volatile bool     _newZone   = false;
static volatile bool     _haveSync  = false;
static volatile uint32_t _syncedAt  = 0;      // seconds since the start
static int               _chipDst   = -1;     // summer time when the clock chip was last set

static uint32_t uptimeSec() { return (uint32_t)(esp_timer_get_time() / 1000000ULL); }

// ── Checks ────────────────────────────────────────────────────────────────────

static bool onlyChars(const char* s, size_t maxLen, const char* extra) {
  size_t n = strlen(s);
  if (n == 0 || n > maxLen) return false;
  for (size_t i = 0; i < n; i++)
    if (!isalnum((unsigned char)s[i]) && !strchr(extra, s[i])) return false;
  return true;
}

bool validTimeServer(const char* s) { return onlyChars(s, sizeof(ntpServer) - 1, ".-"); }

// Characters only: a rule the C library doesn't understand gives UTC
bool validTimeZone(const char* s) {
  return onlyChars(s, sizeof(timeZone) - 1, "<>+-:,./") && strlen(s) >= 4 && (isalpha((unsigned char)s[0]) || s[0] == '<');
}

const char* timeSourceName() {
  if (!timeSynced) return "none";
  switch (timeSource) {
    case TIME_INTERNET: return "internet";
    case TIME_HOTSPOT:  return "hotspot";
    case TIME_RTC:      return "rtc";
    default:            return "none";
  }
}

long internetTimeAge() { return _haveSync ? (long)(uptimeSec() - _syncedAt) : -1; }

bool internetTimeFresh() {
  return ntpEnabled && timeSynced && timeSource == TIME_INTERNET && uptimeSec() - _syncedAt < INTERNET_TIME_FRESH_SEC;
}

// ── Clock and clock chip ──────────────────────────────────────────────────────

static void applyZone() {
  char zone[sizeof(timeZone)];
  portENTER_CRITICAL(&_mux);
  strlcpy(zone, timeZone, sizeof(zone));
  portEXIT_CRITICAL(&_mux);
  setenv("TZ", zone, 1);
  tzset();
}

void setupTimeZone() { applyZone(); }

bool setLocalClock(struct tm& t) {
  t.tm_isdst = -1;  // let the time zone decide about summer time
  time_t epoch = mktime(&t);
  if (epoch == (time_t)-1) return false;
  struct timeval tv = { .tv_sec = epoch, .tv_usec = 0 };
  settimeofday(&tv, nullptr);
  return true;
}

// Write the system clock to the clock chip, to the nearest second
static void setChip() {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  time_t s = tv.tv_sec + (tv.tv_usec >= 500000 ? 1 : 0);
  struct tm t;
  localtime_r(&s, &t);
  _chipDst = t.tm_isdst;
  if (rtcAvailable) ds1307Write(t);
}

bool timeFromHotspot(struct tm& t) {
  if (internetTimeFresh()) return false;
  if (!setLocalClock(t)) return false;
  timeSynced   = true;
  pocsagSynced = true;
  timeSource   = TIME_HOTSPOT;
  setChip();
  return true;
}

void loopTime() {
  if (_clear) {
    _clear = false;
    if (rtcAvailable) ds1307Stop();  // the clock chip gives no time after a restart
    timeSynced   = false;
    pocsagSynced = false;
    timeSource   = TIME_NONE;
    _answer      = false;
    _haveSync    = false;
    LOG("[TIME] Cleared%s\n", ntpEnabled ? ", asking the internet again" : ", waiting for a time message");
    _restart = true;                 // ask again right away
    if (_task) xTaskNotifyGive(_task);
  }

  if (_newZone) {
    _newZone = false;
    struct tm t;
    time_t now = time(nullptr);
    localtime_r(&now, &t);           // still the old zone
    applyZone();
    if (timeSynced) {
      // The hotspot and the clock chip gave local time: that stays the same. Internet time follows the zone.
      if (timeSource != TIME_INTERNET) setLocalClock(t);
      setChip();
    }
    LOG("[TIME] Time zone: %s\n", timeZone);
  }

  if (_answer) {
    _answer = false;
    if (ntpEnabled) {
      bool first = !timeSynced || timeSource != TIME_INTERNET;
      _syncedAt  = uptimeSec();
      _haveSync  = true;
      timeSource = TIME_INTERNET;
      timeSynced = true;
      setChip();
      struct tm t;
      time_t now = time(nullptr);
      localtime_r(&now, &t);
      if (first || debugLogEnabled)
        LOG("[TIME] Set from the internet (%s): %04d-%02d-%02d %02d:%02d:%02d%s\n", _sntpServer,
          t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec,
          rtcAvailable ? " [RTC updated]" : "");
    }
  }

  // Summer time starts or ends: the clock itself follows, the clock chip has to be set
  static unsigned long lastCheck = 0;
  if (timeSynced && millis() - lastCheck >= 1000) {
    lastCheck = millis();
    struct tm t;
    time_t now = time(nullptr);
    localtime_r(&now, &t);
    if (_chipDst < 0) _chipDst = t.tm_isdst;
    else if (t.tm_isdst != _chipDst) {
      setChip();
      LOG("[TIME] %s time%s\n", t.tm_isdst > 0 ? "Summer" : "Winter", rtcAvailable ? " [RTC updated]" : "");
    }
  }
}

// ── Settings ──────────────────────────────────────────────────────────────────

void configureTime(bool enabled, const char* server, const char* zone) {
  portENTER_CRITICAL(&_mux);
  bool other = enabled != ntpEnabled || strcmp(server, ntpServer) != 0;
  bool moved = strcmp(zone, timeZone) != 0;
  ntpEnabled = enabled;
  strlcpy(ntpServer, server, sizeof(ntpServer));
  strlcpy(timeZone,  zone,   sizeof(timeZone));
  portEXIT_CRITICAL(&_mux);
  if (moved) _newZone = true;
  if (other) {
    _restart = true;
    if (_task) xTaskNotifyGive(_task);
  }
}

void clearTime() { _clear = true; }

// ── Internet time (Core 0) ────────────────────────────────────────────────────
// SNTP only runs while there is a network. WiFi.hostByName() in Arduino core 3.x (MQTT uses it too) clears the
// DNS cache from the caller's task on its first call after "has an IP address" changes. If the SNTP client is
// looking up its server at that moment, lwIP stops the ESP32 with an assert in sys_untimeout. So this task makes
// that first call itself and starts SNTP after it.
// Found by Fernando, PU2TQF, in the community edition of the ESP32 MMDVM hotspot.

static void onAnswer(struct timeval*) { _answer = true; }  // runs in the network task: only set a flag

static void onNetwork(arduino_event_id_t event, arduino_event_info_t) {
  if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED || event == ARDUINO_EVENT_WIFI_STA_LOST_IP) _restart = true;
  else if (event != ARDUINO_EVENT_WIFI_STA_GOT_IP) return;
  if (_task) xTaskNotifyGive(_task);
}

static void timeTaskFn(void*) {
  bool running = false;
  for (;;) {
    bool restart = _restart;
    _restart = false;
    bool wanted = ntpEnabled && WiFi.status() == WL_CONNECTED;

    if (running && (restart || !wanted)) {
      esp_sntp_stop();
      while (esp_sntp_enabled()) vTaskDelay(pdMS_TO_TICKS(10));
      running = false;
    }

    if (wanted && !running) {
      portENTER_CRITICAL(&_mux);
      strlcpy(_sntpServer, ntpServer, sizeof(_sntpServer));
      portEXIT_CRITICAL(&_mux);
      IPAddress ip, unused;
      Network.hostByName(ip.fromString(_sntpServer) ? TIME_SERVER_DEFAULT : _sntpServer, unused);
      if (_restart || WiFi.status() != WL_CONNECTED) continue;  // changed while looking up
      esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
      esp_sntp_setservername(0, _sntpServer);
      sntp_set_time_sync_notification_cb(onAnswer);
      esp_sntp_init();
      running = true;
      DLOG("[TIME] Asking %s\n", _sntpServer);
    }
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(30000));
  }
}

void setupInternetTime() {
  WiFi.onEvent(onNetwork);
  xTaskCreatePinnedToCore(timeTaskFn, "timeTask", 4096, nullptr, 1, &_task, 0);
}
