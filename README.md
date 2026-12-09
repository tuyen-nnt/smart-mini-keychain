# Smart Mini Keychain

[![License: PolyForm Noncommercial 1.0.0](https://img.shields.io/badge/license-PolyForm%20Noncommercial%201.0.0-blue)](LICENSE)
[![Commercial use: not allowed](https://img.shields.io/badge/commercial%20use-not%20allowed-red)](#license)

A pocket-sized ESP32-C3 keychain with a 128×64 OLED: an animated robot pet, a clock and
weather that sync themselves over Wi-Fi, two mini games, and a Bluetooth camera shutter
for your phone.

## Features

- **Robot pet emotions.** Animated eyes that blink and look around. Touch to switch between
  *Hello*, *Happy*, *Chill* and *Wow*.
- **Clock.** Time from NTP as soon as Wi-Fi connects, re-synced every 6 hours.
- **Weather.** Temperature and humidity from [Open-Meteo](https://open-meteo.com/), refreshed
  every 15 minutes. It is free, needs no API key and uses HTTPS with real certificate checks
  (Let's Encrypt ISRG roots are embedded). Network work runs in a background task, so games
  and Bluetooth never stutter.
- **Games.** *Flappy Key* and *Snake*.
- **Bluetooth camera shutter.** The keychain pairs as a BLE HID device (bonded, 6-digit
  passkey) and sends *Volume Up*, which takes a photo in the iPhone and Android camera apps.
- **Extras.** A countdown timer, an uptime page and a "lucky hours" page (traditional
  Vietnamese calendar, *giờ hoàng đạo*).
- **Web companion.** A small settings page served by the keychain on your LAN to choose the
  weather city and timezone. Changes need the code shown on the OLED.
- **Wireless updates.** Password-protected ArduinoOTA, plus an HTTP upload fallback.

## Hardware

| Part | Connection |
|---|---|
| ESP32-C3 SuperMini (4 MB flash) | USB-C power |
| SSD1306 OLED 128×64, I²C | SDA → GPIO4, SCL → GPIO5, 3V3, GND |
| TTP223 touch sensor | OUT → GPIO6 (active high), 3V3, GND |
| Push button "LEFT / next" (normally open) | GPIO3 ↔ GND |
| Push button "RIGHT / previous" (normally open) | GPIO7 ↔ GND |

The wiring diagram is in [`docs/wiring.svg`](docs/wiring.svg).

## Controls

| Input | Action |
|---|---|
| GPIO3 short press | Next page |
| GPIO7 short press | Previous page |
| Touch (GPIO6) | Change emotion · timer control · take a photo on the Bluetooth page · flap in Flappy Key · pause Snake |
| Hold GPIO3 for 2–3 s, then release | Start or retry a game |
| Hold GPIO7 for ≥ 2 s in a game | Exit the game |
| Hold GPIO7 for 3 s, then release | Show the 6-digit code (Bluetooth pairing and web settings) |
| Hold GPIO7 for ≥ 10 s, then short press within 10 s | Forget the paired phone |
| Snake while playing | GPIO3 / GPIO7 turn left / right |

Pages: Lucky hours → Pet → Uptime → Timer → Clock → Weather → Flappy Key → Snake → Bluetooth.

## Build and flash

Requirements: Python 3.9+ and a 2.4 GHz Wi-Fi network.

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements-tools.txt

# Create your private config (Wi-Fi + a random OTA password). It is git-ignored.
python tools/keychain.py configure
```

`device_secrets.json` holds your Wi-Fi credentials and the OTA password. It is listed in
`.gitignore`; **never commit it**. See `device_secrets.example.json` for the format.
Optionally set `usb.expected_mac` so the USB uploader refuses to flash any other board.

First flash over USB:

```bash
python tools/keychain.py ports                       # find the serial port
python tools/keychain.py usb --port /dev/ttyACM0     # or /dev/cu.usbmodemXXXX on macOS
```

The serial monitor (115200 baud) prints `Wi-Fi: IP=...` once connected. After that, update
over Wi-Fi:

```bash
python tools/keychain.py wifi                        # uses <hostname>.local
python tools/keychain.py wifi --host <device-ip>
python tools/keychain.py http --host <device-ip>     # fallback; asks for the OLED code
```

Open `http://<device-ip>/` (or `http://<hostname>.local/`) from a phone or laptop on the same
network to choose the weather city. The default city is Ho Chi Minh City (UTC+7). Add your
own city to the `cities` list in `include/web_page.h`.

## Pair your phone

1. Hold GPIO7 for 3 s and release. The OLED shows a 6-digit code.
2. On the phone: **Settings → Bluetooth → Mini Key C3**, then enter the code.
3. Open the camera app, go to the Bluetooth page on the keychain and touch the sensor to
   take a photo.

The protocol details are in [`docs/BLUETOOTH_PROTOCOL.md`](docs/BLUETOOTH_PROTOCOL.md).

## Tests

Host-side unit tests (g++ with sanitizers, no hardware needed):

```bash
./tools/test_logic.sh
./tools/test_sync.sh
python -m unittest tests/test_upload_tools.py
```

## Project layout

```
include/, src/   firmware (Arduino on ESP32-C3, PlatformIO)
tests/           host unit tests
tools/           build config generator and upload helper
docs/            wiring diagram, Bluetooth protocol
```

## Third-party software

- [Adafruit SSD1306](https://github.com/adafruit/Adafruit_SSD1306),
  [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library) and
  [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO) (BSD license)
- [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) (Apache-2.0)
- Weather data by [Open-Meteo](https://open-meteo.com/) (CC BY 4.0)

## License

[PolyForm Noncommercial 1.0.0](LICENSE). You may use, study, modify and share this project
for **personal, educational, research and other noncommercial purposes**, as long as you
keep the `Required Notice` line from [`NOTICE`](NOTICE).

**Commercial use is not allowed.** This includes selling the firmware, selling devices or kits
that run it, and using it in a paid product or service. For a commercial license, open an
issue or contact the author through GitHub.

Third-party libraries keep their own licenses (see above).
