# Ulanzi UniversalMesh

**Replacement firmware for the Ulanzi TC001 pixel clock, built on [UniversalMesh](https://github.com/johestephan/UniversalMesh).**

It turns the clock into a small message display: it shows the time, pager messages from your MMDVM hotspot, messages
from your mesh and anything you send it from Home Assistant, MQTT or a script. You set it up from your browser.

### ⚡ [Install it with the web flasher](https://javastraat.github.io/ulanzi-espnow/)

Only a USB-C cable and Chrome or Edge needed.

![Dashboard with a live copy of the display](screenshots/main.png)

## Contents

- [What it does](#what-it-does)
- [Install](#install)
- [First steps](#first-steps)
- [Buttons](#buttons)
- [Web pages](#web-pages)
- [Send a message to the clock](#send-a-message-to-the-clock)
- [Home Assistant](#home-assistant)
- [Updating](#updating)
- [Hardware](#hardware)
- [Build it yourself](#build-it-yourself)
- [Problems?](#problems)
- [Credits](#credits)
- [License](#license)

More detail: [Reference](docs/REFERENCE.md) (web API, all settings, how the code works) · [Changelog](CHANGELOG.md)

## What it does

- **Clock** with six faces: calendar, classic, weekday, big digits, big animated digits, and binary. The time comes from
  the internet, with your time zone and automatic summer time.
- **Pager messages (POCSAG)** straight from an MMDVM hotspot over ESP-NOW, or passed on by the mesh.
- **UniversalMesh**: the clock is a node in your mesh. With the Home key of your coordinator it uses UniversalMesh v2:
  readings go out encrypted, and messages on your Home channel appear on the display.
- **Emergency channel 112**: these messages are shown in red, with an icon of your choice.
- **Temperature, humidity and battery** on the display, with colors that change with the value.
- **Home Assistant** through MQTT, with automatic discovery of sensors, switches and buttons.
- **Custom apps**: your own screens in the rotation, filled with live values from MQTT topics.
- **Icons** from the LaMetric gallery by number, or your own GIF and JPEG files.
- **Extras**: screensaver, transitions between screens, automatic brightness, sounds, settings backup and updates over WiFi.

## Install

1. Open the **[web flasher](https://javastraat.github.io/ulanzi-espnow/)** in Chrome or Edge on a computer, and choose the
   8 MB or 4 MB version.
2. Connect the clock with a USB-C data cable and click **Connect and install**.
3. Pick your WiFi network and enter the password. The clock restarts and shows its address.

This replaces the original Ulanzi firmware. The web flasher page explains how to back that up first.

No WiFi question in the browser? Connect to the WiFi network `Ulanzi-AP` (password `ulanzi1234`) and open
`http://192.168.4.1/wifi`.

## First steps

Open the address of the clock in your browser. The address also scrolls over the display after a restart.

| What | Where |
|---|---|
| **Change the standard passwords** of the access point and of wireless updates. Everyone can read them in the source code. | WiFi, Firmware |
| **Choose your time zone.** The standard setting is Central Europe (the Netherlands). | Settings |
| **Join your mesh:** switch on UniversalMesh and enter the Home key of your coordinator | UniversalMesh |
| **Receive pager messages** from your hotspot | UniversalMesh |
| **Choose icons** for messages, temperature, humidity and battery | Files |
| **Choose a clock face**, colors and which screens rotate | Display |
| **Connect Home Assistant** | MQTT |

**The time** comes from the internet as soon as the clock is on your WiFi. Without internet, the clock uses the time
messages (POCSAG RIC 224) from your MMDVM hotspot, straight or through the mesh. The built-in clock chip (RTC) keeps the
time through a restart. As long as the clock has no time, a blue light moves over the display.

**Same WiFi channel:** ESP-NOW only works when the clock and the sender (hotspot or coordinator) are on the same 2.4 GHz
channel. The easiest way is to put them on the same WiFi network.

**Which coordinator?** The clock looks for the coordinator that has the same Home key. The coordinator has to answer that
search, as the one in [UniversalMeshGui](https://github.com/javastraat/UniversalMeshGui) does. Without a Home key the
clock uses UniversalMesh v1.

> The web pages have no login. Anyone in your network can open them and read the settings, including passwords. Don't make
> the clock reachable from the internet.

## Buttons

| Button | Short press | Long press |
|---|---|---|
| **Left** | Next brightness: auto, night, dim, medium, bright | |
| **Middle** | Show the last message again | Open or close the menu |
| **Right** | Next screen: clock, temperature, humidity, battery | |

In the menu, the middle button goes to the next item. Left switches it off and right switches it on. The menu has screen
rotation, screensaver, pager messages, status dots and button sound. **SHOW IP** and **UPDATE** start with left or right.

## Web pages

| | |
|---|---|
| ![UniversalMesh page](screenshots/mesh.png) | ![Display page](screenshots/display.png) |
| **UniversalMesh:** what to receive, Home key, last messages | **Display:** faces, colors, rotation, transitions |
| ![Files page](screenshots/files.png) | ![Firmware page](screenshots/firmware.png) |
| **Files:** icons and file manager | **Firmware:** update, or go back to the previous version |

There are also pages for custom apps, WiFi (up to six networks), MQTT, sounds and names, backup, system information, the
serial log and a full-screen live display.

## Send a message to the clock

With curl:

```bash
curl -X POST http://ulanzi-espnow.local/api/display/message -d "text=Dinner is ready" -d "icon=/icons/1077.jpg" -d "beep=true"
```

`ulanzi-espnow` is the standard name of the clock. Did you choose another name on the Settings page? Then use that one, or
the IP address. `icon` and `beep` are optional. The icon has to be on the clock already, see the Files page.

With MQTT, to the topic `ulanzi/text/display_message/set` (`ulanzi` is the node ID on the MQTT page):

```json
{"text": "Dinner is ready", "icon": "/icons/1077.jpg", "beep": true}
```

### Custom apps

A custom app is a screen of your own in the rotation, up to eight in total. Make one on the **Apps** page or send it to
`ulanzi/custom_app/<name>/set`. A topic between double braces is replaced by its latest value:

```json
{"text": "{{home/power}} W", "color": "#00FF00", "icon": "/icons/1095.gif", "duration": 10}
```

[All fields](docs/REFERENCE.md#custom-apps) · [Examples](extras/custom_apps)

## Home Assistant

1. Enter your MQTT broker on the **MQTT** page and switch on **Enable MQTT** and **HA Auto-Discovery**.
2. Click **Save & Reboot**.

The clock appears in Home Assistant as a device with its sensors, switches, brightness, screensaver and buttons, plus a
text field to send a message. [All entities](docs/REFERENCE.md#home-assistant-entities)

## Updating

- **Over WiFi:** open **Firmware**, then **Update Options**, and click **Online Update**. The page also shows whether there
  is a new version. Your browser downloads the file, so it needs internet access.
- **Over USB:** use the web flasher and don't tick "erase". Your WiFi, settings and icons stay.
- **Back to the previous version:** the clock keeps the last two. Switch on the **Firmware** page.

Make a copy of your settings now and then on the **Backup** page. The file contains your passwords, so keep it to yourself.

## Hardware

Made for the **Ulanzi TC001**: ESP32, 32×8 LEDs, three buttons, buzzer, light sensor, battery, clock chip (DS1307) and
temperature/humidity sensor (SHT31). There is an 8 MB and a 4 MB version, for the size of the flash memory in the clock.
The pins are in the [reference](docs/REFERENCE.md#hardware-and-pins).

## Build it yourself

You need [PlatformIO](https://platformio.org/). It downloads all libraries by itself.

```bash
git clone https://github.com/javastraat/ulanzi-espnow.git
cd ulanzi-espnow
pio run -e ulanzi-tc001-8mb -t upload     # 4 MB version: ulanzi-tc001-4mb
pio device monitor
```

Pins, default values and the update addresses are in `src/config.h`. Leave `WIFI_SSID` and `WIFI_PASSWORD` empty if you
share your build: they end up in the `.bin` file. Everything else can be set in the browser.

`./build-firmware.sh` makes a release: both flash sizes, normal and beta, and the files for the web flasher. It also
commits and pushes them; use `--no-commit` to only build.

## Problems?

| Problem | Try this |
|---|---|
| A blue light keeps moving over the display | The clock has no time yet. Check that it is on your WiFi, and that **Internet Time** is on and the time server is right on the Settings page |
| The time is one or more hours off | Choose your time zone on the Settings page |
| No messages from the hotspot or mesh | Check on the Info page that the clock is on the same WiFi channel, and on the UniversalMesh page that receiving is switched on |
| Home channel keeps searching | The Home key and channel name must be exactly the same as on the coordinator |
| Clock not found at `.local` | Check the name on the Settings page, or use the IP address: press the middle button long, go to **SHOW IP** and press right |
| WiFi changed | The clock starts its own network `Ulanzi-AP` when it can't connect. Open `http://192.168.4.1/wifi` |

Something else? [Open an issue](https://github.com/javastraat/ulanzi-espnow/issues).

## Credits

- **[UniversalMesh](https://github.com/johestephan/UniversalMesh)** by Joerg Stephan, PD8JO, is the base this project is
  built on. The mesh network, its channels and its encryption all come from there. Thank you!
- **[UniversalMeshGui](https://github.com/javastraat/UniversalMeshGui)**: coordinators and sensor nodes that work with this clock.
- **[AWTRIX 3](https://github.com/Blueforcer/awtrix3)** by Blueforcer: the big clock digits come from there, and it
  inspired the custom apps and status dots.
- **[LaMetric](https://developer.lametric.com/icons)** and everyone who made icons for its gallery: the clock can use them by
  number.
- **[ESP Web Tools](https://esphome.github.io/esp-web-tools/)** by ESPHome: the web flasher.
- The makers of [FastLED](https://github.com/FastLED/FastLED), [ArduinoJson](https://github.com/bblanchon/ArduinoJson),
  [PubSubClient](https://github.com/knolleary/pubsubclient), [AnimatedGIF](https://github.com/bitbank2/AnimatedGIF),
  [TJpg_Decoder](https://github.com/Bodmer/TJpg_Decoder), [SHT31](https://github.com/RobTillaart/SHT31) and the
  [Arduino core for ESP32](https://github.com/espressif/arduino-esp32).

Not made or supported by Ulanzi.

## License

© 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO

**Non-Commercial License:**

- **Free for everyone** to use, study, change and share, without charging for it.
- **Keep the credits.** You may only share changed versions under this same license, with their source code.
- **No commercial use** without written consent: no selling the software, or clocks and other hardware with it installed.

Full terms: [LICENSE](LICENSE). UniversalMesh, the big clock digits from AWTRIX 3 and the libraries keep their own licenses:
see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
