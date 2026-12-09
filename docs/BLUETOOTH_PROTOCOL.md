> v0.4.4 controls: GPIO7 short press is Previous, GPIO3 short press is Next. GPIO7 no longer sends a shutter report. Inside either game, GPIO7 hold >=2s exits; pairing/forget holds apply outside game pages only. Snake uses short 03/07 for steering only while playing.

# C3 Companion 0.3.0 — no-app iPhone contract

The supported user flow is Safari on the same LAN for data sync, and iOS Settings
Bluetooth pairing for the HID camera button. Safari cannot access Web Bluetooth.
No iPhone application, server account, weather API key or cloud deployment is needed.

## Hardware and compatibility

ESP32-C3 SuperMini, flash 4 MB (BLE public address = Wi-Fi MAC + 2).
Arduino ESP32 2.0.17 / PlatformIO espressif32 6.12.0, NimBLE-Arduino **1.4.3** pinned.
OLED SSD1306 SDA4/SCL5; TTP223 active-high6; original button3; active-low photo7.
GPIO10 remains input. The two OTA slots and provisioning mechanism are unchanged.
OTA start sends a HID release before blocking and suspends BLE writes/photo events.

## HID

Primary service 0x1812; HID info 0x2A4A = `11 01 00 02`.
Report map 0x2A4B defines Consumer Control, Report ID 1, one unsigned 16-bit array
usage 0..1023. Input Report 0x2A4D has Report Reference descriptor `01 01` (0x2908).
The GATT report payload excludes the report ID: `E9 00` is Volume Increment,
`00 00` is release. The firmware releases after 90 ms, cooldown 500 ms, with no
blocking delay. Disconnect clears stored report state and drops queued commands.
Only an authenticated subscribed owner link can receive notifications.
Device Information includes manufacturer, firmware version and PnP using the actual
Espressif USB vendor/product of this C3 (303A:1001); no fabricated battery level.

HID cannot identify the active iPhone application or confirm a photo saved.
The firmware never claims SAVED; it only reports `sent_volume_up`.

## Security and ownership

Bonding + MITM + Secure Connections requested, display-only 6-digit passkey.
Owner identity is stored in the dedicated `keychain_ble` NVS namespace, one bond.
Unrecognized peers are disconnected; a new owner requires no existing owner and
a live physical pairing window. GPIO7 >=3s release opens a 180s window. USB bench
command `pair` does the same and prints the code only to local serial. Codes are
not included in HTTP status, URLs, deployment reports or browser storage.
GPIO7 >=10s release opens a reset confirmation; a short press within 10s confirms.

BLE writes are authenticated in the host callback, copied into a bounded FreeRTOS
queue and applied in the main loop. Connection handle plus connection generation
reject stale writes. All data mutation, OLED drawing and HTTP work are serialized
on the main loop; NimBLE callback state uses atomics/short locks.

## HTTP, port 80

GET `/` serves the embedded page; GET `/api/status` exposes firmware/connection
health. With a valid code it also exposes the current clock/weather snapshot.
POST `/api/time`: URL-encoded `utc` (seconds), `offset` (minutes east of UTC).
POST `/api/weather`: URL-encoded `temperature` (°C ×10), `humidity` (0–100),
`condition` (WMO 0–99), `observed`, `expires` (UTC seconds), `city` (ASCII 1–48).

Authenticated requests use `X-Keychain-Pin` during the physical 180s window.
Host must be the device's current IP or configured `.local` name. If an Origin
is supplied, it must match that host. No CORS allow-origin or cross-site POST is
provided. Five bad codes cause a 30s lockout. HTTP is a LAN convenience interface,
not TLS. Existing ArduinoOTA authentication remains separate.

TIME: Unix range 2024-01-01..2100-01-01, offset −840..840. WEATHER requires valid
clock; temperature −1000..1000, humidity 0..100, WMO 0..99, observed not more than
5 min in the future, expiry in [observed, observed+3600]. Validation precedes an
atomic commit. Public API replies 200 only after applying; invalid data 400,
missing/expired PIN 401, host/origin mismatch 403, code lockout 429.

Browser fetches current Open-Meteo data over HTTPS; uses observed+1800 as TTL.
On network failure it may resend same-city cache preserving original timestamps.
UTC uses the phone system clock, anchored to `esp_timer_get_time`, and continues
without a network. Reboot invalidates time/cache; NVS contains owner only, not a
pretend restored wall clock. No periodic network weather polling on the C3.

## Optional custom GATT

Service `6d6b0001-7b1e-4d31-9a7f-8e4ad0a4a101` beside HID. RX replaces the first
UUID group with `6d6b0010` (Write/ENC/AUTHEN); STATUS uses `6d6b0011` (Read/Notify,
ENC/AUTHEN). This is for compatible clients, not Safari on iPhone.

Each frame is <=20 bytes: version u8=1, opcode u8, request u16 LE, index u8,
count u8, payload_length u8, <=13 payload bytes. <=256-byte message, <=20 fragments,
strict ordering and same request/type/count, 3s assembly timeout. Non-final
fragments have 13 bytes. Opcode TIME=1: UTC u64 LE + offset i16 LE (10 bytes).
WEATHER=2: temperature i16, humidity u8, WMO u8, observed u32, expires u32,
ASCII city without NUL (13..60 bytes). HELLO=6: empty. STATUS opcode 0x80 uses
matching request and `[opcode, result]`, 0=OK, 1=invalid data. Only the most recent
request hash/result is cached for serialized retries; no unbounded replay database.
