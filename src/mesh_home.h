/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#pragma once
// UniversalMesh v2 Home channel. With a Home key the clock sends its readings encrypted, to the one coordinator that has
// the same key. The key is set on the ESP-NOW page and lives only in NVS. Without a key the clock speaks v1.
// Only for receiver.cpp.

#include <Arduino.h>
#include <WiFi.h>
#include <esp_random.h>
#include <memory>
#include <UniversalMesh.h>
#include "globals.h"
#include "serial_log.h"

// Our own v2 packet types, the same as in UniversalMeshGui: a node asks everyone on the Home channel for its
// coordinator, the coordinator answers with the same random number.
constexpr uint8_t HOME_SEARCH_ASK    = 0x70;
constexpr uint8_t HOME_SEARCH_ANSWER = 0x71;
constexpr size_t  HOME_SEARCH_LEN    = 4;

constexpr unsigned long HOME_SEARCH_MS = 10000;    // ask again after this long without an answer
constexpr unsigned long HOME_LOST_MS   = 200000;   // the library registers every 60 s: three answers missed

// As long as we have no coordinator the library registers with this address, which nobody has. Without it the library
// would take any coordinator in range.
#define HOME_NOBODY "02:00:00:00:00:00"

// The library puts received packets in its queue from its own ESP-NOW callback, but the clock needs that callback itself
// for the POCSAG and DMR packets. The library's function is private; this template is the one place where C++ lets us
// name it. meshFeed() returns that function.
typedef void (*MeshFeedFn)(const uint8_t* data, size_t len, const uint8_t* senderMac, int16_t rssi, void* mesh);
MeshFeedFn meshFeed();
template <MeshFeedFn F> struct MeshFeedAccess { friend MeshFeedFn meshFeed() { return F; } };
template struct MeshFeedAccess<&UniversalMesh::transportRecvWrapper>;

static struct {
  bool          active;                    // a Home key is set: v2 instead of v1
  bool          waiting;                   // asked, no answer yet
  bool          answered;                  // answer received, homeLoop() registers with it
  bool          found;                     // wijkMac is our coordinator
  uint8_t       number[HOME_SEARCH_LEN];
  uint8_t       wijkMac[6];
  unsigned long foundMs;
  unsigned long lastAskMs;
} home = {};

static void homeForget(UniversalMesh& mesh) {
  uint8_t nobody[6];
  umParseMacString(HOME_NOBODY, nobody);
  mesh.registerWithWijk(nobody);
  home.found = home.waiting = home.answered = false;
  home.lastAskMs = millis() - HOME_SEARCH_MS;   // ask right away
  homeState = HOME_SEARCHING;
}

// At start and after a change on the ESP-NOW page
static void homeSetup(UniversalMesh& mesh) {
  home.active = homeKey[0] != '\0';
  homeState   = HOME_OFF;
  if (!home.active) return;

  std::unique_ptr<UMNodeConfig> cfg(new UMNodeConfig);   // too large for the stack
  UMConfig::loadDefaults(*cfg);
  strlcpy(cfg->nodeName,         mdnsName,    sizeof(cfg->nodeName));
  strlcpy(cfg->preferredWijkMac, HOME_NOBODY, sizeof(cfg->preferredWijkMac));
  UMChannelSlot& slot = cfg->channels[UM_WIJK_CHANNEL_SLOT];
  slot.enabled = true;
  strlcpy(slot.channelId, homeChannelName, sizeof(slot.channelId));
  strlcpy(slot.key,       homeKey,         sizeof(slot.key));
  mesh.configureFromConfig(*cfg);
  homeForget(mesh);
}

// Did this packet really come in encrypted with the Home key? (The library has checked the key by now.)
static bool homeIsHome(UniversalMesh& mesh, const MeshPacketV2* packet) {
  return mesh.findChannelSlotByHash(packet->channelHash) == UM_WIJK_CHANNEL_SLOT &&
         !umHasFlag(packet, UM_FLAG_UNENCRYPTED_HAM);
}

// Call first in the v2 callback. True = it was a search packet, nothing more to do.
static bool homeReceive(UniversalMesh& mesh, const MeshPacketV2* packet, const uint8_t* payload, size_t len) {
  if (packet->payloadType != HOME_SEARCH_ASK && packet->payloadType != HOME_SEARCH_ANSWER) return false;
  if (packet->payloadType == HOME_SEARCH_ANSWER && home.waiting && len == HOME_SEARCH_LEN &&
      homeIsHome(mesh, packet) && memcmp(payload, home.number, HOME_SEARCH_LEN) == 0) {
    umMacCopy(home.wijkMac, packet->srcMac);
    home.waiting  = false;
    home.answered = true;
  }
  return true;
}

// Runs the library, looks for our coordinator and keeps homeState up to date. True = connected.
static bool homeLoop(UniversalMesh& mesh) {
  mesh.update();
  unsigned long now = millis();

  // The clock is on Wi-Fi, so the mesh has to follow the Wi-Fi channel
  static unsigned long lastChannelCheck = 0;
  if (now - lastChannelCheck >= 1000) {
    lastChannelCheck = now;
    if (WiFi.status() == WL_CONNECTED && WiFi.channel() != mesh.wifiChannel())
      mesh.transport().setChannel(WiFi.channel());
  }

  if (home.answered) {
    home.answered = false;
    home.found    = true;
    home.foundMs  = now;
    mesh.registerWithWijk(home.wijkMac);
    LOG("[HOME] Coordinator %02X:%02X:%02X:%02X:%02X:%02X has our Home key\n", home.wijkMac[0], home.wijkMac[1],
        home.wijkMac[2], home.wijkMac[3], home.wijkMac[4], home.wijkMac[5]);
  }

  if (!home.found) {
    if (now - home.lastAskMs >= HOME_SEARCH_MS) {
      home.lastAskMs = now;
      esp_fill_random(home.number, HOME_SEARCH_LEN);
      home.waiting = true;
      const uint8_t anyWijk[6] = {0};   // zeros = stay on ESP-NOW, not over LoRa
      uint8_t everyone[6];
      umMacSetBroadcast(everyone);
      mesh.sendV2Dial(homeChannelName, anyWijk, everyone, HOME_SEARCH_ASK, 0x00, home.number, HOME_SEARCH_LEN);
    }
    return false;
  }

  // Every registration answer from our coordinator updates its entry in this list
  const UMWijkEntry* e = mesh.localWijkDirectory().find(home.wijkMac);
  bool registered = e && (long)(e->lastSeenMs - home.foundMs) >= 0;
  if (now - (registered ? e->lastSeenMs : home.foundMs) >= HOME_LOST_MS) {
    LOG("[HOME] Coordinator lost, searching again\n");
    homeForget(mesh);
    return false;
  }
  if (registered && homeState != HOME_CONNECTED) {
    strlcpy(homeCoordinator, e->wijkName, sizeof(homeCoordinator));
    homeState = HOME_CONNECTED;
    LOG("[HOME] Registered with %s\n", homeCoordinator);
  }
  return registered;
}
