# HomePilot ESP32 firmware

PlatformIO firmware for the HomePilot room controller. It reads the DHT11
(temperature + humidity) and an ambient light sensor and POSTs the readings to
the Django backend. It also polls the desired light/fan state, drives the two
relays, and reports the actual relay states back to Django.

## Hardware

| Function            | GPIO |
| ------------------- | ---- |
| DHT11 data          | 4    |
| Ambient light (ADC) | 32   |
| Light relay         | 5    |
| Fan relay           | 18   |

## Configuration (required before building)

Wi-Fi and backend settings live in `include/secrets.h`, which is **git-ignored**
so real credentials are never committed. Create it from the template:

```bash
cp include/secrets.example.h include/secrets.h
```

Then edit `include/secrets.h`:

```c
#define WIFI_SSID "your-wifi-ssid"
#define WIFI_PASSWORD "your-wifi-password"
#define SERVER_BASE_URL "http://192.168.1.50:9000"   // no trailing slash
```

The build fails with a clear message if `include/secrets.h` is missing.

`SERVER_BASE_URL` must be reachable from the ESP32, so run Django bound to all
interfaces, not just localhost:

```bash
python manage.py runserver 0.0.0.0:9000
```

## Relay activation level

Relay modules differ: some turn on with a HIGH output, some with LOW. Set the
two constants at the top of `src/main.cpp` to match your module:

```c
const int RELAY_ON = HIGH;   // active-HIGH module (default)
const int RELAY_OFF = LOW;
// For an active-LOW module, swap them:
// const int RELAY_ON = LOW;
// const int RELAY_OFF = HIGH;
```

Both relays start **off** at boot. The firmware only writes to a relay pin when
the desired state differs from the state already applied.

## Build and upload

```bash
pio run            # build
pio run -t upload  # flash
pio device monitor # serial log at 115200 baud
```

## How it talks to the backend

Sensor readings (unchanged) — `POST /api/sensors/readings/`:

```json
{"temperature": 23.45, "humidity": 55.50, "light_level": 1234}
```

Desired state polled every 2 s — `GET /api/device/desired/`:

```json
{"light_state": true, "fan_state": false, "revision": 3}
```

Only `light_state` and `fan_state` are used; `revision` is ignored.

State report after the relays are applied — `POST /api/device/report/`:

```json
{"reported_light_state": true, "reported_fan_state": false}
```

The firmware only toggles a relay when the desired state differs from the state
already applied, and reports the actual states on change (and once at startup).
Sensor submission and device control run on independent, non-blocking `millis()`
timers.

## Security note

The development backend has no device authentication yet. Before exposing the
API beyond a trusted local network, add per-device authentication (for example a
device token) and HTTPS. See `backend/README.md` for the full list.
