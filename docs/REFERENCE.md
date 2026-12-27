# Reference

Everything in detail. New here? Start with the [README](../README.md).

- [Hardware and pins](#hardware-and-pins)
- [What is on the display](#what-is-on-the-display)
- [POCSAG addresses (RIC)](#pocsag-addresses-ric)
- [UniversalMesh](#universalmesh)
- [Custom apps](#custom-apps)
- [Icons and files](#icons-and-files)
- [Names and wireless updates](#names-and-wireless-updates)
- [Web API](#web-api)
- [Home Assistant entities](#home-assistant-entities)
- [Stored settings (NVS)](#stored-settings-nvs)
- [Calibration](#calibration)
- [How the code works](#how-the-code-works)
- [Implementation notes](#implementation-notes)

## Hardware and pins

| Component | Detail |
|---|---|
| MCU | ESP32-WROOM-32D · Xtensa LX6 240 MHz · 8 MB or 4 MB flash |
| LED Matrix | 32×8 WS2812B · serpentine wiring · GPIO32 |
| Buzzer | Passive piezo · GPIO15 · LEDC PWM |
| LDR | GL5516 ambient light sensor · GPIO35 |
| Buttons | Left GPIO26 · Middle GPIO27 · Right GPIO14 (active LOW, pull-up) |
| Battery | 4400 mAh LiPo · voltage divider on GPIO34 |
| RTC | DS1307 (optional) · I2C · SDA GPIO21 · SCL GPIO22 |
| Temp/Humidity | SHT31 (optional) · I2C address 0x44 · same bus as RTC |

## What is on the display

Priority order (highest wins):

| Priority | Mode | Trigger | Default color |
|---|---|---|---|
| 1 | **OTA progress** | OTA update started | Cyan bar on row 7 |
| 2 | **Message** | Pager, mesh, web or MQTT message | Amber, emergency 112 red |
| 3 | **IP scroll** | WiFi connected at boot | Green |
| 4 | **Icon preview** | Show button on the Files page | — |
| 5 | **Screensaver** | Idle timeout | GIF animation |
| 6 | **Clock** | Default | Configurable |
| 6 | **Temperature** | Button / auto-rotate | Dynamic zone color |
| 6 | **Humidity** | Button / auto-rotate | Dynamic zone color |
| 6 | **Battery** | Button / auto-rotate | Dynamic zone color |
| — | **Scanner** | No time yet | Blue pulse |

All steady-state colors (clock, POCSAG) and zone threshold colors (temp/hum/bat) are
set on the Display page and saved on the clock.

### Messages

- **Static** (message fits on screen): displayed for `POCSAG_STATIC_MS` (default 10 s) then clock resumes.
  Icon animates at its natural GIF frame rate. Text is centered in the space to the right of the icon.
- **Scrolling** (message too wide): icon pinned at x=0, text scrolls left at `POCSAG_SCROLL_SPEED_MS`
  (default 75 ms/pixel), repeated `POCSAG_SCROLL_PASSES` (default 2) times.
  Text is clipped so it disappears behind the pinned icon rather than overlapping it.
- Buzzer beeps once on receive (configurable per-type: boot / POCSAG / click).
- Auto-rotate pauses while a message is active; rotation timer resets when it clears.

### Temperature / Humidity / Battery

- Each mode draws a configurable icon from LittleFS at x=0, followed by the value centered
  in the remaining space.
- If no icon file is set or the file is missing, the value is centered across the full 32 pixels.
- **Temperature** is displayed as `21.45°` — a custom degree symbol glyph (small circle) is
  rendered from the font table; the `C` suffix is omitted to save space.
- Colors are dynamic: three zones (Low / Mid / High) with independently configurable
  threshold values and colors, set on the Display page.

### Clock

Six selectable clock faces (choose one on the Display page):

| Face | Style |
|---|---|
| Calendar | Calendar page with the date, HH:MM and a dot for each weekday |
| Classic | HH:MM:SS |
| Weekday | HH:MM:SS and a mark for each weekday |
| Big | HH:MM in large digits |
| Big animated | Large digits in moving rainbow colors, or in the colors of `/bigtime.gif` if you upload one |
| Binary | Hours, minutes and seconds as rows of bits |

### Where the time comes from

1. **Internet** (SNTP): asked every 3 hours while the clock is on WiFi. Can be switched off on the Settings page.
2. **Time message** on RIC 224, `YYYYMMDDHHMMSS<YYMMDDHHmmSS>` in local time: straight from the hotspot, or passed on by
   UniversalMesh (works even if direct POCSAG is switched off). Not used if the internet gave the time less than 7 hours ago.
3. **Clock chip** (DS1307, if fitted): after a restart, until one of the others gives the time.

The scanner animation (blue pulse) plays as long as there is no time.

The time zone is a POSIX rule, such as `CET-1CEST,M3.5.0,M10.5.0/3`, so summer time is automatic. The clock itself runs on
UTC and the clock chip holds local time. The chip is set after every answer from the internet, after every time message that
is used, and when summer time starts or ends. If you choose another time zone, internet time changes with it. A time from the
hotspot or the clock chip was local time already, so it stays the same.

### Screensaver

- Activates after a configurable idle timeout (seconds).
- Plays a 32×8 GIF stored in `/screensaver/` on LittleFS.
- Any button press, incoming POCSAG message, or OTA event cancels the screensaver.
- Set it on the Display page.

### Auto-rotate

Cycles clock → temperature → humidity → battery → custom apps on a configurable timer (1–60 s).
Sensor modes are skipped if SHT31 is not detected.
Pauses during POCSAG messages and restores the previous mode when done.

### Boot screen

Displays the device name letter by letter in rainbow colours at startup.
The name (default `ULANZI`, max 8 characters) is configurable from the Settings page
**Device Name** card and persisted to NVS — no recompile needed.
`loadSettings()` runs before `drawBootScreen()` so the saved name is always shown.

## POCSAG addresses (RIC)

| RIC | Role |
|---|---|
| 224 | **Time beacon** — `YYYYMMDDHHMMSS<YYMMDDHHmmSS>` · sets the clock, in local time, while it has no internet time |
| 8 | **Callsign** — transmitter ID; trailing digits are stripped before display |
| 208 · 200 · 216 · 4520 · 4521 | **Excluded** — logged but never shown on the matrix |
| *any other* | **Displayed** — static or scrolling depending on length |

You can change all of these on the UniversalMesh page. The defaults are in `config.h`.

## UniversalMesh

The clock uses the [UniversalMesh](https://github.com/johestephan/UniversalMesh) library by Joerg Stephan, PD8JO.

| | Without Home key (v1) | With Home key (v2) |
|---|---|---|
| Coordinator | The first one that answers | Only the one with the same Home key |
| Readings (temperature, humidity) | Every minute, not encrypted | Every minute, encrypted |
| Sign of life | Every 2 minutes, with the name of the clock | Every minute, by the library |
| On the display | Pager messages passed on by the mesh | The same, text messages on the Home channel and emergency channel 112 |
| Only in the message list | Sensor readings, sign of life and other messages | Sensor readings and the public channel |

The coordinator search in v2 isn't part of UniversalMesh itself. The clock sends a random number on the Home channel (type
`0x70`), and the coordinator with the same key sends it back (type `0x71`), see `src/mesh_home.h`.
[UniversalMeshGui](https://github.com/javastraat/UniversalMeshGui) coordinators do this.

**Exclude App IDs** on the UniversalMesh page hides message types, such as `5,6` for signs of life and names.

Using raw ESP-NOW without the mesh? Then the sender, such as an MMDVM hotspot, needs the MAC address of the clock. It is on
the Info page.

## Custom apps

Send JSON to the MQTT topic `<node>/custom_app/<name>/set` or to `/api/custom_apps`. An empty message, `{}` or `null` over
MQTT deletes the app. Up to 8 apps, names up to 15 characters. They are saved on the clock.

| Field | Default | Meaning |
|---|---|---|
| `text` | | Text, up to 63 characters. `{{topic}}` becomes the latest value of that MQTT topic |
| `icon` | none | File on the clock such as `/icons/x.gif`, or only its name such as `55505`: looks for `.gif` and `.jpg` in `/icons/` |
| `color` | `#FFFFFF` | Text color |
| `duration` | 0 | Seconds on the display; 0 = the rotation interval |
| `lifetime` | 0 | Seconds until the app disappears; 0 = never |
| `center` | false | true = still and centered, false = scrolling |
| `scrollSpeed` | 0 | Milliseconds per step, up to 255; 0 = standard |
| `pushIcon` | 0 | Accepted for AWTRIX messages, but has no effect yet |
| `repeat` | true | false = scroll once |
| `show` | true | In the rotation or not |

There are examples in [extras/custom_apps](../extras/custom_apps).

## Icons and files

| Folder | Contents |
|---|---|
| `/icons/` | GIF or JPEG icons, 8×8 pixels works best |
| `/screensaver/` | GIF files of exactly 32×8 pixels |
| `/bigtime.gif` | Optional 32×8 animation that colors the digits of the big animated clock face |
| `/customapps/` · `/backups/` | Custom apps and settings snapshots, managed by the clock |

The Files page downloads icons from the [LaMetric gallery](https://developer.lametric.com/icons) by number. There are
examples in [extras](../extras).

## Names and wireless updates

The hostname is set under **Device Name** on the Settings page and is used after a restart. The clock is then at
`http://<hostname>.local/`, `ulanzi-espnow` by default.

Updating straight from PlatformIO or the Arduino IDE uses the same hostname, port 3232 and the password from the Firmware
page. For PlatformIO, set `upload_port` in `platformio.ini` and use `ulanzi-tc001-8mb-ota` or `ulanzi-tc001-4mb-ota`.

## Web API

All endpoints respond with JSON unless noted. POST bodies use
`application/x-www-form-urlencoded` unless stated otherwise. Settings are saved immediately. There is no login.

### Status & display

| Method | Endpoint | Description |
|---|---|---|
| GET | `/api/status` | Full JSON — hostname, role, IP, channel, uptime, time-sync flags, time source, time, DMR/POCSAG counts, POCSAG log, brightness, LDR, battery, MAC, SSID, RSSI, free heap, buzzer settings, SHT31, display mode, rotate settings |
| GET | `/api/leds` | 256-pixel RRGGBB hex string (`RRGGBBRRGGBB…`) for live canvas rendering |

### Brightness

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| POST | `/api/brightness` | `auto=0/1` · `level=0-255` | Set automatic or fixed brightness |

### Buzzer

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| POST | `/api/buzzer` | `boot_en=0/1` · `boot_vol=0-255` · `pocsag_en=0/1` · `pocsag_vol=0-255` · `click_en=0/1` · `click_vol=0-255` | Save buzzer settings |
| POST | `/api/buzzer/test` | `type=boot/pocsag/click` · `vol=1-255` | Play a test tone immediately |

### Display rotation

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| POST | `/api/rotate` | `enabled=0/1` · `interval=1-60` | Auto-rotate on/off and interval (seconds) |
| GET | `/api/screens` | — | Built-in screens in the rotation, as a sum: 1 = clock, 2 = temperature, 4 = humidity, 8 = battery |
| POST | `/api/screens` | `screens=0-15` | Choose those screens |
| GET | `/api/clockface` | — | Current clock face |
| POST | `/api/clockface` | `face=0-5` | 0 calendar, 1 classic, 2 weekday, 3 big, 4 big animated, 5 binary |
| GET | `/api/transition` | — | Current transition and its speed |
| POST | `/api/transition` | `effect=0-10` · `speed=100-2000` | 0 none, 1 fade, 2 wipe, 3 slide, 4 blink, 5 reload, 6 curtain, 7 ripple, 8 crossfade, 9 push down, 10 random · speed in ms |

### Icons

| Method | Endpoint | Params | Description |
|---|---|---|---|
| GET | `/api/icons` | — | Current icon paths |
| POST | `/api/icons` | `temp_icon` · `hum_icon` · `bat_icon` · `poc_icon` · `hass_icon` · `web_icon` · `e112_icon` | Save icon file paths |
| POST | `/api/icons/preview` | `path=/icons/file.gif` | Show icon on matrix for 5 s |

### Display colors

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| GET | `/api/colors` | — | All current color and threshold values |
| POST | `/api/colors` | See table below | Update any combination of colors / thresholds |

POST `/api/colors` accepts any subset of:

| Param | Format | Meaning |
|---|---|---|
| `clock` | `#RRGGBB` | Clock text color |
| `poc` | `#RRGGBB` | POCSAG message text color |
| `tmp_thr_lo` · `tmp_thr_hi` | float (°C) | Temperature zone thresholds |
| `t_lo` · `t_mid` · `t_hi` | `#RRGGBB` | Temperature zone colors (below lo / between / above hi) |
| `hum_thr_lo` · `hum_thr_hi` | float (%) | Humidity zone thresholds |
| `h_lo` · `h_mid` · `h_hi` | `#RRGGBB` | Humidity zone colors |
| `bat_thr_lo` · `bat_thr_hi` | integer 0-100 (%) | Battery zone thresholds |
| `b_lo` · `b_mid` · `b_hi` | `#RRGGBB` | Battery zone colors |

### Screensaver

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| GET | `/api/screensaver` | — | Current screensaver settings (`enabled`, `timeout`, `file`, `active`, `brightness`) |
| POST | `/api/screensaver` | `enabled=0/1` · `timeout=1-3600` · `file=/screensaver/x.gif` · `brightness=-2 to 255` | Save screensaver settings (`brightness`: -2 = automatic, 0-255 = fixed) |
| POST | `/api/screensaver/test` | `action=test/stop` | Start or stop screensaver immediately |

### Indicators

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| GET | `/api/indicators` | — | Current indicator state (`enabled`) |
| POST | `/api/indicators` | `enabled=0/1` | Toggle status dots on the right edge of the matrix |

### Virtual buttons

| Method | Endpoint | Description |
|---|---|---|
| POST | `/api/btn/left` | Left button: next brightness |
| POST | `/api/btn/middle` | Middle button: show the last message again |
| POST | `/api/btn/right` | Right button: next screen |

### Show a message

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| POST | `/api/display/message` | `text=...` · `icon=/icons/x.gif` · `beep=true/false` | Show a message on the display, as form fields or as JSON |

Form fields:

```bash
curl -X POST http://ulanzi-espnow.local/api/display/message -d "text=Hello from curl"
```

With icon and beep:

```bash
curl -X POST http://ulanzi-espnow.local/api/display/message -d "text=Doorbell" -d "icon=/icons/bell.gif" -d "beep=true"
```

JSON:

```bash
curl -X POST http://ulanzi-espnow.local/api/display/message \
  -H "Content-Type: application/json" \
  -d '{"text":"Dinner ready","icon":"/icons/bell.gif","beep":true}'
```

### Device identity

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| GET | `/api/bootname` | — | Current boot screen name |
| POST | `/api/bootname` | `name=MYNAME` | Set boot screen name (1–8 chars, auto-uppercased) |
| GET | `/api/mdnsname` | — | Current mDNS/OTA hostname |
| POST | `/api/mdnsname` | `name=mydevice` | Set mDNS/OTA hostname (1–31 chars, a-z 0-9 -) · reboot to apply |

### Time

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| GET | `/api/time` | — | Settings and state: `enabled`, `server`, `tz`, `time` (local, empty = no time), `summer`, `source` (`internet`, `hotspot`, `rtc` or `none`), `last_sync` (seconds since the last answer from the internet, -1 = none), `rtc` (clock chip found) |
| POST | `/api/time` | `enabled=1` `server=pool.ntp.org` `tz=CET-1CEST,M3.5.0,M10.5.0/3` | Change the settings, send only what changes. `tz` is a POSIX rule of 4–47 characters |
| POST | `/api/rtc/clear` | — | Forget the time and stop the clock chip. With internet time on, the clock asks for the time again right away |

A `+` in the time zone has to be encoded, which curl can do:

```bash
curl -X POST http://ulanzi-espnow.local/api/time --data-urlencode "tz=<+0545>-5:45"
```

### UniversalMesh and pager messages

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| GET | `/api/espnow/modes` | — | Enabled protocol flags (`pocsag`, `dmr`, `espnow2`) |
| POST | `/api/espnow/modes` | `pocsag=0/1` · `dmr=0/1` · `espnow2=0/1` | Switch receiving on or off (`espnow2` = UniversalMesh) |
| GET | `/api/espnow` | — | RIC settings and excluded App IDs |
| POST | `/api/espnow` | `time_ric` · `call_ric` · `excl_rics` · `excl_appids` (the last two comma-separated) | Save these settings |
| GET | `/api/espnow/home` | — | Home channel: `state` (0 = no key, 1 = searching, 2 = connected), `coordinator` |
| POST | `/api/espnow/home` | `name` · `key` (empty = keep) or `remove=1` | Set or remove the Home key |
| GET | `/api/espnow/v2log` | — | Last UniversalMesh messages |

### MQTT

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| GET | `/api/mqtt` | — | All MQTT settings + connection status |
| POST | `/api/mqtt` | `enabled=0/1` · `broker=host` · `port=1883` · `user=` · `pass=` · `node=node-id` · `prefix=homeassistant` · `ha_name=` · `discovery=0/1` | Save MQTT settings and reconnect |
| POST | `/api/mqtt/discovery` | — | Re-send Home Assistant auto-discovery payloads |
| GET | `/api/hass/log` | — | Last messages received over MQTT |
| GET | `/api/web/log` | — | Last messages sent through `/api/display/message` |

### Filesystem

| Method | Endpoint | Body / Query params | Description |
|---|---|---|---|
| GET | `/api/fs` | — | LittleFS total / used / available bytes |
| GET | `/api/fs/ls?path=/dir` | `path` (query) | List one directory (name, path, isDir, size) |
| GET | `/api/fs/download?path=/file` | `path` (query) | Download file as attachment |
| POST | `/api/fs/delete` | `path=/file` | Delete file or empty directory |
| POST | `/api/fs/mkdir` | `path=/newdir` | Create directory |
| POST | `/api/fs/rename` | `from=/old` · `to=/new` | Rename / move file or directory |
| GET | `/api/files` | — | Recursive flat listing of all files (`name`, `size`) |
| POST | `/api/files/upload?dir=/icons` | multipart form data | Upload file to specified directory |
| POST | `/api/files/delete` | `name=/file` | Delete file (legacy — prefer `/api/fs/delete`) |

### Custom apps

| Method | Endpoint | Body / Query params | Description |
|---|---|---|---|
| GET | `/api/custom_apps` | — | List the apps |
| POST | `/api/custom_apps` | JSON with `name` and the fields below | Make or change an app |
| DELETE | `/api/custom_apps?name=NAME` | `name` (query) | Delete an app |
| POST | `/api/custom_apps/toggle` | `name=NAME` | Show or hide an app in the rotation |

The fields are under [Custom apps](#custom-apps).

### WiFi

| Method | Endpoint | Body / Query params | Description |
|---|---|---|---|
| GET | `/api/wifi-slots` | — | The six saved networks, without passwords |
| GET | `/api/wifi-slot?slot=0-5` | `slot` (query) | One saved network, with its password |
| POST | `/api/save-wifi-slot` | `slot=0-5` · `label` · `ssid` · `password` | Save a network |
| POST | `/api/reset-wifi-slot` | `slot=0-5` | Put a slot back to its default |
| POST | `/api/save-wifi-ap` | `ssid` · `password` (8 or more characters) · `channel=1-13` · `retries=1-40` | Save the access point; `retries` × 0.5 s is how long each network is tried |
| POST | `/api/reset-wifi-ap` | — | Put the access point back to its defaults |
| GET | `/api/wifiscan` | — | Search for networks, takes about 3 seconds |

### Firmware

| Method | Endpoint | Body params | Description |
|---|---|---|---|
| GET | `/api/firmware-info` | — | Version, size, partitions and wireless update settings, with the password |
| POST | `/api/ota-upload` | `.bin` file as multipart form data | Install firmware. With `?confirm=1` the clock waits for confirmation before it restarts |
| POST | `/api/ota-confirm` · `/api/ota-cancel` | — | Answer that question |
| POST | `/api/partition-switch` | `partition=app0/app1` | Start the other firmware version |
| POST | `/api/save-ota-settings` | `enabled=0/1` · `port` · `password` | Save the wireless update settings and restart |
| POST | `/api/reset-ota-settings` | — | Put them back to their defaults |

### Backup

| Method | Endpoint | Body / Query params | Description |
|---|---|---|---|
| GET | `/api/backup/export` | — | All settings as a text file, **with passwords and Home key** |
| POST | `/api/backup/import` | that text as the body | Put settings back |
| GET | `/api/backup/snapshots` | — | List the snapshots saved on the clock |
| POST | `/api/backup/snapshot/save` · `load` · `delete` | `name` | Save, put back or delete a snapshot |
| GET | `/api/backup/snapshot/download?name=NAME` | `name` (query) | Download a snapshot |

### Serial log

| Method | Endpoint | Params | Description |
|---|---|---|---|
| GET | `/api/serial/log?cursor=N` | `cursor` (query, default 0) | Fetch new log lines since cursor; returns `{data, cursor}` |
| POST | `/api/serial/clear` | — | Clear the in-memory serial log buffer |

### Debug logging

| Method | Endpoint | Body | Description |
|---|---|---|---|
| GET | `/api/debug` | — | Returns `{"debug": true/false}` |
| POST | `/api/debug` | raw body: `true` or `false` (JSON, `Content-Type: application/json`) | Enable or disable verbose logging (`[GIF]`, `[SHT31]`, etc.) |

### System

| Method | Endpoint | Description |
|---|---|---|
| GET | `/api/sysinfo` | Chip model, revision, cores, CPU MHz, temp, heap, PSRAM, flash, sketch, MD5, partition, reset reason, SDK, Arduino version, mDNS status, build timestamp, webTask stack |
| GET | `/api/tasks` | webTask, mqttTask and timeTask free stack watermarks (bytes) |
| GET | `/api/nvs/namespaces` | List all NVS namespaces |
| GET | `/api/nvs/keys?ns=NAME` | List keys, types, and values in a namespace (sensitive values masked) |
| POST | `/api/reboot` | Reboot immediately |
| POST | `/api/factory-reset` | Clear all NVS settings and reboot |

## Home Assistant entities

When MQTT is enabled with auto-discovery, the device registers itself as a device in Home
Assistant and creates the following entities automatically.

### Sensors (read-only)

| Entity ID | Name | Unit | Notes |
|---|---|---|---|
| `sensor.<ha_name>_temperature` | Temperature | °C | SHT31 only — not created if sensor absent |
| `sensor.<ha_name>_humidity` | Humidity | % | SHT31 only |
| `sensor.<ha_name>_battery_pct` | Battery | % | Calculated from raw ADC |
| `sensor.<ha_name>_battery_mv` | Battery Voltage | mV | |
| `sensor.<ha_name>_rssi` | WiFi RSSI | dBm | |
| `sensor.<ha_name>_uptime` | Uptime | s | |
| `sensor.<ha_name>_ldr_raw` | LDR Raw | — | Raw ADC (0–4095) |
| `sensor.<ha_name>_pocsag_msg` | POCSAG Message | — | Last received message text |
| `sensor.<ha_name>_pocsag_count` | POCSAG Count | — | Total packets received |
| `sensor.<ha_name>_dmr_count` | DMR Count | — | Total packets received (RECV_DMR only) |
| `sensor.<ha_name>_display_mode` | Display Mode | — | Active screen name (`clock`, `temp`, etc.) |

### Switches (read + command)

| Entity ID | Name | Controls |
|---|---|---|
| `switch.<ha_name>_auto_brightness` | Brightness Auto | Auto-brightness on/off |
| `switch.<ha_name>_buzzer_boot` | Buzzer Boot Sound | Enable/disable |
| `switch.<ha_name>_buzzer_pocsag` | Buzzer POCSAG | Enable/disable |
| `switch.<ha_name>_buzzer_click` | Buzzer Button Click | Enable/disable |
| `switch.<ha_name>_auto_rotate` | Rotate Screens | Enable/disable |
| `switch.<ha_name>_screensaver` | Screensaver | Enable/disable |
| `switch.<ha_name>_indicators` | Indicators | Enable/disable status dots |
| `switch.<ha_name>_debug_log` | Debug Log | Enable/disable verbose logging |

### Selects (read + command)

| Entity ID | Name | Options |
|---|---|---|
| `select.<ha_name>_brightness_preset` | Brightness Preset | Off · Night · Dim · Medium · Bright · Custom |
| `select.<ha_name>_screensaver_brightness` | Screensaver Brightness | Auto · Off · Night · Dim · Medium · Bright |
| `select.<ha_name>_screensaver_file` | Screensaver File | Files from `/screensaver/` on LittleFS + None |

### Numbers (read + command)

| Entity ID | Name | Range |
|---|---|---|
| `number.<ha_name>_brightness` | Brightness | 1–255 |
| `number.<ha_name>_buzzer_boot_vol` | Buzzer Boot Volume | 1–255 |
| `number.<ha_name>_buzzer_pocsag_vol` | Buzzer POCSAG Volume | 1–255 |
| `number.<ha_name>_buzzer_click_vol` | Buzzer Click Volume | 1–255 |
| `number.<ha_name>_auto_rotate_interval` | Rotate Interval | 1–60 s |
| `number.<ha_name>_screensaver_timeout` | Screensaver Timeout | 10–3600 s |

### Text (command)

| Entity ID | Name | Action |
|---|---|---|
| `text.<ha_name>_display_message` | Display Message | Show a message on the display |

### Buttons (trigger only)

| Entity ID | Name | Action |
|---|---|---|
| `button.<ha_name>_btn_left` | Button Left | Next brightness |
| `button.<ha_name>_btn_middle` | Button Middle | Show the last message again |
| `button.<ha_name>_btn_right` | Button Right | Next screen |
| `button.<ha_name>_reboot` | Reboot | Reboot device immediately |
| `button.<ha_name>_clear_rtc` | Clear RTC | Forget the time and stop the clock chip · internet time comes back by itself |

`<ha_name>` is the **HA Device Name** on the MQTT page. Empty means the node ID, `ulanzi` by default.

Topics: state in `<node>/<type>/<id>/state`, commands to `<node>/<type>/<id>/set`, and for buttons `<node>/button/<id>/command`
with `PRESS`.

## Stored settings (NVS)

All settings are in NVS namespace `ulanzi`, the WiFi networks in `wifi`. Defaults apply on first boot or after
flashing new firmware that adds a new key.

| Key | Type | Default | Setting |
|---|---|---|---|
| `auto_br` / `br_mode` | u8 / u8 | 1 / 0 | Automatic brightness / mode: 0 auto, 1 night, 2 dim, 3 medium, 4 bright |
| `brightness` | u8 | 50 | Manual brightness level (0–255) |
| `buz_boot_en` / `buz_boot_vol` | u8 / u8 | 1 / 80 | Boot chime enable / volume |
| `buz_poc_en` / `buz_poc_vol` | u8 / u8 | 1 / 80 | POCSAG beep enable / volume |
| `buz_clk_en` / `buz_clk_vol` | u8 / u8 | 1 / 60 | Button click enable / volume |
| `rot_en` / `rot_sec` / `rot_screens` | u8 / u8 / u8 | 0 / 5 / 15 | Rotation on / interval (s) / screens, see `/api/screens` |
| `clk_face` | u8 | 0 | Clock face, see `/api/clockface` |
| `trans_eff` / `trans_spd` | u8 / u16 | 1 / 400 | Transition, see `/api/transition` / speed (ms) |
| `icon_temp` / `icon_hum` / `icon_bat` / `icon_poc` / `icon_hass` / `icon_web` / `icon_112` | string | `""` | Icon file paths (LittleFS) |
| `scr_en` / `scr_timeout` / `scr_file` | u8 / u16 / string | 0 / 60 / `""` | Screensaver enable / timeout / GIF file |
| `scr_bright` | i32 | 50 | Screensaver brightness (-2 = automatic, 0-255 = fixed) |
| `clk_col` | u32 (RGB) | 16777215 (white) | Clock text color |
| `poc_col` | u32 (RGB) | 16752640 (amber) | Message text color |
| `tmp_thr_lo` / `tmp_thr_hi` | blob (float) | 16.0 / 20.0 | Temperature thresholds (°C) |
| `tmp_col_lo` / `tmp_col_mid` / `tmp_col_hi` | u32 (RGB) | blue / green / orange | Temperature zone colors |
| `hum_thr_lo` / `hum_thr_hi` | blob (float) | 30.0 / 50.0 | Humidity thresholds (%) |
| `hum_col_lo` / `hum_col_mid` / `hum_col_hi` | u32 (RGB) | orange / green / blue | Humidity zone colors |
| `bat_thr_lo` / `bat_thr_hi` | u8 / u8 | 30 / 60 | Battery thresholds (%) |
| `bat_col_lo` / `bat_col_mid` / `bat_col_hi` | u32 (RGB) | red / yellow / green | Battery zone colors |
| `debug_log` | u8 | 0 | Verbose logging (`[GIF]`, `[SHT31]`, etc.) |
| `ind_en` | u8 | 1 | Status dot indicators enabled |
| `recv_pocsag` | u8 | 1 | POCSAG receive mode enabled |
| `recv_dmr` | u8 | 0 | DMR receive mode enabled |
| `recv_espnow2` | u8 | 0 | UniversalMesh receive mode enabled |
| `home_name` | string | `"home"` | UniversalMesh v2 Home channel name |
| `home_key` | string | `""` | Home key; empty = UniversalMesh v1 |
| `ntp_en` | u8 | 1 | Internet time |
| `ntp_server` | string | `"pool.ntp.org"` | Time server |
| `tz` | string | `"CET-1CEST,M3.5.0,M10.5.0/3"` | Time zone, POSIX rule with summer time |
| `ric_time` | u32 | 224 | Time-beacon RIC |
| `ric_call` | u32 | 8 | Callsign RIC |
| `ric_excl` | string | `"224,208,200,216,4520,4521"` | Excluded RICs (comma-separated) |
| `mesh_excl_app` | string | `""` | Excluded UniversalMesh App IDs (comma-separated, up to 8) |
| `mqtt_en` | u8 | 0 | MQTT enabled |
| `mqtt_broker` | string | `""` | MQTT broker hostname or IP |
| `mqtt_port` | u16 | 1883 | MQTT broker port |
| `mqtt_user` / `mqtt_pass` | string / string | `""` / `""` | MQTT credentials |
| `mqtt_node` | string | `"ulanzi"` | MQTT node ID (topic prefix) |
| `mqtt_prefix` | string | `"homeassistant"` | HA discovery prefix |
| `mqtt_ha_name` | string | `""` | Home Assistant device name |
| `mqtt_disc` | u8 | 0 | HA auto-discovery enabled |
| `boot_name` | string | `"ULANZI"` | Boot screen device name (max 8 chars, uppercase) |
| `mdns_name` | string | `"ulanzi-espnow"` | Hostname on the network → `<name>.local` |
| `ota_en` / `ota_port` / `ota_pass` | u8 / i32 / string | 1 / 3232 / `"ulanzi"` | Wireless updates from Arduino IDE or PlatformIO |

## Calibration

### LDR auto-brightness

Watch `ldr_raw` in the dashboard while adjusting room lighting:

```cpp
#define LDR_ADC_DARK    1600   // ADC when sensor is fully covered (darkest condition)
#define LDR_ADC_BRIGHT  4000   // ADC in your brightest normal lighting
#define LDR_MIN_BRIGHTNESS  5  // minimum brightness in auto mode (0–255)
```

Brightness is EMA-smoothed (¼ weight per 2 s sample) to prevent flickering.
Re-enabling auto mode snaps immediately to the current LDR reading.

### Battery ADC

The TC001 uses a large voltage divider — raw ADC range is 510–660, not a simple 1:2 ratio.

```cpp
#define BAT_RAW_EMPTY  510   // ADC reading at fully depleted (~3.0 V)
#define BAT_RAW_FULL   660   // ADC reading at fully charged (~4.2 V)
```

Watch `battery_raw` in `/api/status` at full and empty charge to recalibrate.

## How the code works

Two FreeRTOS tasks on separate cores keep the display smooth even during web requests:

| Core | Task | Responsibility |
|---|---|---|
| **0** | `webTask` (8 KB stack) | `WebServer.handleClient()` + `ArduinoOTA.handle()` |
| **0** | `mqttTask` (9 KB stack) | MQTT connect / reconnect · state publish · HA discovery |
| **0** | ESP-NOW `onReceive()` | Interrupt-driven — enqueues POCSAG packets via `xQueueSendFromISR` |
| **1** | Arduino `loop()` | Display, buttons, sensors, POCSAG queue drain |

POCSAG packets travel Core 0 → Core 1 through a FreeRTOS queue (`pocsagRxQueue`, depth 4).
All display state is written only from Core 1, eliminating data races without mutexes.

### Source files

All source files live under `src/`. The project is built with PlatformIO.

| File | Purpose |
|---|---|
| `src/main.cpp` | Global variable definitions · `setup()` · `loop()` |
| `src/config.h` | All compile-time constants and pin assignments |
| `src/globals.h` | Shared `extern` declarations and packet structs |
| `src/display.h/.cpp` | Font tables · drawing helpers · brightness · indicators · auto-rotate · screensaver · display loop |
| `src/clockface.h/.cpp` | Six selectable clock face renderers (Calendar, Classic, Weekday, Big, Big animated, Binary) |
| `src/receiver.h/.cpp` | ESP-NOW callback · POCSAG/DMR/UniversalMesh processing · WiFi setup |
| `src/mesh_home.h` | UniversalMesh v2 Home channel: finds the coordinator with the same Home key |
| `src/improv_wifi.h/.cpp` | WiFi setup over USB from the web flasher (Improv Serial) |
| `src/net_time.h/.cpp` | Time zone · internet time (SNTP) · which time counts · keeps the clock chip up to date |
| `src/sensor.h/.cpp` | DS1307 RTC (direct I2C) · SHT31 temperature/humidity |
| `src/buzzer.h/.cpp` | Non-blocking LEDC tone engine |
| `src/buttons.h/.cpp` | Debounced button handler |
| `src/menu.h/.cpp` | On-device button menu system |
| `src/transition.h/.cpp` | Screen transition effects between display modes |
| `src/custom_apps.h/.cpp` | AWTRIX3-compatible custom app slots (up to 8 simultaneous apps, MQTT-driven) |
| `src/nvs_settings.h/.cpp` | NVS Preferences load/save |
| `src/filesystem.h/.cpp` | LittleFS initialisation |
| `src/serial_log.h/.cpp` | In-memory ring-buffer for `LOG()` output (served via `/api/serial/log`) |
| `src/mqtt.h/.cpp` | MQTT client · Home Assistant auto-discovery · state publish |
| `src/web_server.h/.cpp` | ArduinoOTA + mDNS + WebServer page routes + asset routes |
| `src/web_handlers_display.h/.cpp` | API handlers: status, brightness, buzzer, icons, colors, screensaver, indicators, buttons |
| `src/web_handlers_espnow.h/.cpp` | API handlers: ESP-NOW modes, RIC settings, UniversalMesh log |
| `src/web_handlers_files.h/.cpp` | API handlers: filesystem browser, serial log, file upload/download |
| `src/web_handlers_mqtt.h/.cpp` | API handlers: MQTT settings and discovery |
| `src/web_handlers_system.h/.cpp` | API handlers: sysinfo, tasks, device name, NVS, reboot, factory reset, debug |
| `src/web_handlers_backup.h/.cpp` | API handlers: settings backup and snapshots |
| `src/web_handlers_wifi.h/.cpp` | API handlers: WiFi networks, access point, search |
| `src/web/styles.h` | Shared CSS + light/dark theme + modal helpers |
| `src/web/navigation.h` | Shared nav bar + LIVE overlay modal |
| `src/web/main.h` | Home/dashboard page + `/live` fullscreen page |
| `src/web/display.h` | Display settings page |
| `src/web/settings.h` | Device settings page (buzzer, device name, system actions) |
| `src/web/espnow.h` | UniversalMesh page (`/mesh`): Home key, what to receive, RICs, messages |
| `src/web/info.h` | System information page |
| `src/web/files.h` | File manager page |
| `src/web/firmware.h` | Firmware update / OTA page |
| `src/web/page_writer.h` | Sends the WiFi and Firmware pages in pieces while they are built |
| `src/web/mqtt.h` | MQTT configuration page |
| `src/web/serial.h` | Serial monitor page |
| `src/web/apps.h` | Custom apps manager page |
| `src/web/wifi.h` | WiFi network configuration page |
| `src/web/backup.h` | Backup / restore configuration page |
| `src/web/pwa_icon.h` | PWA manifest + app icons (served as `/manifest.json`, `/favicon.ico`) |

## Implementation notes

- **`WiFi.setSleep(false)`** is required — WiFi power-save CPU pauses interrupt the RMT
  peripheral used by WS2812B, causing color glitches on every `FastLED.show()`.
- **`webTask` stack ≥ 8 KB** — `/api/status` allocates `char json[2500]` + `char logBuf[1100]`
  on the stack (~3.7 KB locals). Do not reduce below 6 KB.
- **`loadSettings()` before `drawBootScreen()`** — NVS (Preferences) is independent of
  LittleFS and can be read before the filesystem is mounted. Moving the call earlier ensures
  the saved boot name, brightness, and all other settings are applied before anything is
  displayed.
- **AnimatedGIF looping** — `playFrame` returns 1 while frames remain, 0 on the last frame
  of a non-looping GIF, and negative on a decode error. GIFs with the Netscape infinite-loop
  extension auto-rewind internally (never return 0). To make all GIFs loop regardless of
  their metadata, the code closes the file handle on `result == 0` so the next call to
  `_gifEnsureOpen` reopens from frame 0. `result < 0` returns `ICON_DRAW_FAILED` to trigger
  the bitmap fallback.
- **AnimatedGIF `_gif.begin()`** must be called before every `_gif.open()` — `_gif.close()`
  resets internal pixel byte order state.
- **TJpg_Decoder**: use the `getFsJpgSize(&w, &h, path, LittleFS)` overload — the
  `getFsJpgSize(File)` overload takes `fs::File` by value, whose destructor closes the
  shared file handle before `drawFsJpg` can use it.
- **I2C (DS1307 + SHT31)**: both devices share Wire and are accessed only from Core 1, so no
  mutex is needed. The web pages, MQTT and the time client only set a flag; `loopTime()` does the rest.
- **SNTP only runs while there is a network**, and `timeTask` calls `Network.hostByName()` once before it starts SNTP.
  In Arduino core 3.x that function clears the DNS cache on its first call after "has an IP address" changes. If SNTP is
  looking up its server at that moment, lwIP stops with an assert in `sys_untimeout`. Found by Fernando, PU2TQF, in the
  community edition of the ESP32 MMDVM hotspot.
- **Time zone list**: `ZONES` in `src/web/settings.h`, from the IANA time zone database (2026f). Countries change their
  rules now and then.
- **POCSAG display state** is written only from Core 1 via `processPocsagPacket()` called
  in `loop()`. The ESP-NOW callback on Core 0 uses `xQueueSendFromISR` to avoid data races.
- **mDNS + OTA hostname** share a single `mdnsName` value from NVS. Both use it at boot:
  `WiFi.setHostname(mdnsName)`, `ArduinoOTA.setHostname(mdnsName)`, `MDNS.begin(mdnsName)`.
  A **reboot is required** after changing the hostname — `MDNS.end()`/`begin()` at runtime
  is unreliable on ESP32 Arduino. The `/api/mdnsname` response includes `"reboot":true`.
