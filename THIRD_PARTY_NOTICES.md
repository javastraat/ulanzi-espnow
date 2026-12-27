# Third-Party Notices

The Ulanzi UniversalMesh software is licensed under the terms in [LICENSE](LICENSE).
The components below are **not** covered by that license. They remain under
their own licenses, and their copyright notices must be kept.

## The base of this project

### UniversalMesh — fetched at build time (`platformio.ini`), part of the firmware

The mesh network: ESP-NOW communication, channels and encryption (v2, pinned to commit 43b5a50).

- Copyright 2026 Joerg Stephan, PD8JO
- License: Apache License 2.0, full text in [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt)
- Source code: https://github.com/johestephan/UniversalMesh

## In this repository

### AWTRIX 3 — big clock digits in `src/clockface.cpp`

The table `BIGDIGITS` and the positions of the digits, adapted for this project.

- Author: Blueforcer
- License: Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International
  (https://creativecommons.org/licenses/by-nc-sa/4.0/)
- Source: https://github.com/Blueforcer/awtrix3

### Time zone rules — `src/web/settings.h`

From the IANA time zone database, which is in the public domain: https://www.iana.org/time-zones

### Example icons and animations — `extras/icons/`, `extras/screensaver/`

Collected as examples. They belong to their own makers and are not part of the firmware. Some come from the LaMetric icon
gallery, such as 6363.

## Used from the internet

### LaMetric icon gallery

The Files page of the clock shows and downloads icons by number. Your browser gets them from LaMetric when you ask for
them; they are not part of the firmware.

- The icons belong to LaMetric and the people who made them
- Gallery: https://developer.lametric.com/icons

### ESP Web Tools — used by the web flasher (`docs/index.html`)

- Author: ESPHome
- License: Apache License 2.0
- Source code: https://github.com/esphome/esp-web-tools

## Libraries — fetched at build time, part of the firmware

| Library | License | Source code |
|---|---|---|
| FastLED | MIT | https://github.com/FastLED/FastLED |
| ArduinoJson | MIT | https://github.com/bblanchon/ArduinoJson |
| PubSubClient | MIT | https://github.com/knolleary/pubsubclient |
| SHT31 | MIT | https://github.com/RobTillaart/SHT31 |
| AnimatedGIF | Apache License 2.0 | https://github.com/bitbank2/AnimatedGIF |
| TJpg_Decoder, with TJpgDec by ChaN | see its license | https://github.com/Bodmer/TJpg_Decoder |
| Arduino core for ESP32 | LGPL 2.1 | https://github.com/espressif/arduino-esp32 |

## Names

Ulanzi, LaMetric, AWTRIX and Home Assistant are names of their owners. They are only used here to say what this project
works with. None of them made or supports it.
