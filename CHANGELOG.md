# Changelog

Versions are named after their date, such as `20261227_ULANZI`. The newest is at the top.

## Next version

**New**
- The clock takes the time from the internet, with your own time zone and automatic summer time. The time zone and the time
  server are in the new **Time** card on the Settings page. The standard setting is Central Europe (the Netherlands).
- The clock chip is set from the internet too, so the time is right straight after a restart.
- The dashboard shows where the time comes from.

**Changed**
- Time messages from the hotspot or the mesh (RIC 224) only set the clock while it has no internet time.
- **Clear RTC & Time Sync** is now in the Time card. With internet time on, the time is back after a few seconds.

**Fixed**
- The clock lost its time when a wireless update from Arduino IDE or PlatformIO failed.
- As long as the clock had no time, the display and the web pages could hang for a few seconds.

Thanks to Fernando, PU2TQF, who found a crash in the ESP32 network code that can happen with internet time. The clock avoids
it.

## 20261227 (27 December 2026)

**New**
- UniversalMesh v2: with a Home key the clock finds its own coordinator, sends its readings encrypted and shows messages
  from the Home channel. Without a key it still uses v1.
- Emergency messages on channel 112 are shown in red and can have their own icon.
- Online update through the browser. The clock asks for confirmation before it restarts.
- [Web flasher](https://javastraat.github.io/ulanzi-espnow/): install the firmware from Chrome or Edge, without any tools.
- Set up WiFi over USB: the web flasher lists the networks the clock can see and connects it to yours.
- Reference with all web addresses, settings and Home Assistant entities, and this changelog.

**Changed**
- The firmware no longer contains a WiFi login. A clock that used the built-in login keeps its connection: it saves that
  login itself after the update.
- The ESP-NOW page is now called UniversalMesh and is at `/mesh`. The old address still works.
- New license: free for everyone, not only for radio amateurs, but still no commercial use. Parts made by others are in
  `THIRD_PARTY_NOTICES.md`.
- Every page and source file shows the copyright and the credit for UniversalMesh.
- The README is rewritten and corrected.

**Fixed**
- The version check and icon download failed because the clock ran out of memory. The browser does these now.
- The WiFi and Firmware pages use much less memory.
- Some small icons were refused by a newer version of the GIF library. The version is now fixed.

## 20260402 (2 April 2026)

**Changed**
- Less mesh traffic: readings every minute, sign of life every two minutes.

## 20260330 (30 March 2026)

**New**
- UniversalMesh: the clock is a node in the mesh. It reports its temperature and humidity, and shows pager messages that
  the mesh passes on.
- Separate versions for 8 MB and 4 MB flash.

**Changed**
- Built with PlatformIO instead of the Arduino IDE.
- Digits at the end of the transmitter callsign (RIC 8) are no longer shown.

## 20260322 (22 March 2026)

**New**
- Receives ESP-NOW v2 packets, with its own message list.
- Separate message lists for the web, MQTT and pager messages.

## 20260321 (21 March 2026)

**New**
- Custom apps, with their own page and values from MQTT topics.
- Big animated digits as a clock face.
- Transitions between screens.
- Choose which screens are in the rotation.

**Changed**
- Short messages stay on the display for 10 seconds.

## 20260320 (20 March 2026)

First version: clock, POCSAG and DMR reception over ESP-NOW, web pages, MQTT and Home Assistant. On the same day also:

- Up to six WiFi networks, and an access point when none of them works.
- Updates from the web page and from the button menu.
- Messages from curl and Home Assistant, with icons.
- Settings backup.
- Six clock faces.
