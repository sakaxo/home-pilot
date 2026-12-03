# Firmware

The HomePilot firmware runs on the ESP32. It reads the DHT11 and LDR, posts sensor readings to Django, polls the desired light and fan states, drives two relay outputs, and reports the states it applied.

The firmware is a **PlatformIO** project at `firmware/HomePilot/`. The entry point is `src/main.cpp`. The earlier Arduino `.ino` sketch has been removed; the PlatformIO project is the current source.

The firmware was **not compiled or uploaded** during this documentation pass.

## 1. Project structure

```text
firmware/HomePilot/
├── platformio.ini       Board, framework and library declarations
├── src/main.cpp         Entry point and application logic
├── include/             secrets.example.h, local secrets.h, default README
├── lib/                 Default private-library README; no project libraries
├── test/                Default test README; no tests
├── .pio/                Local build and dependency cache (ignored by Git)
└── README.md            Project notes; some statements are stale
```

The directory to open in PlatformIO or VS Code is `firmware/HomePilot/`, not the repository root.

## 2. Dependencies

`platformio.ini` declares:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps = 
	adafruit/DHT sensor library@^1.4.7
	bblanchon/ArduinoJson@^6.21.5
```

| Dependency | Role |
|---|---|
| Espressif32 platform (`esp32dev`) | ESP32 toolchain and board definitions; platform version not pinned |
| Arduino framework | `Arduino.h`, `WiFi.h`, `HTTPClient.h` |
| Adafruit DHT sensor library | DHT11 reads |
| ArduinoJson | Desired-state JSON parsing |
| Adafruit Unified Sensor | Transitive dependency of the DHT library |

PlatformIO resolves these automatically on first build. The local `.pio` cache recorded ArduinoJson `6.21.6`, DHT sensor library `1.4.7` and Adafruit Unified Sensor `1.1.15`, but those are local artifacts, not repository declarations.

## 3. Configuration

The current `src/main.cpp` defines the Wi-Fi credentials and three complete API URLs in source:

```cpp
const char* ssid = "...";
const char* password = "...";

const char* sensorUrl = "http://COMPUTER_LAN_IP:8000/api/sensors/readings/";
const char* deviceUrl = "http://COMPUTER_LAN_IP:8000/api/device/desired/";
const char* reportUrl = "http://COMPUTER_LAN_IP:8000/api/device/report/";
```

Use the development computer's **reachable LAN address**, not `localhost` or `127.0.0.1`. The repository source currently contains a private address and port `9000`; the intended documentation port is `8000`. Do not commit real credentials or private addresses.

### `secrets.h` is present but not wired in

`include/secrets.example.h` defines `WIFI_SSID`, `WIFI_PASSWORD` and `SERVER_BASE_URL`, and a local `include/secrets.h` exists. However:

- `src/main.cpp` does not include either file;
- `platformio.ini` has no force-include flag;
- the firmware uses its own constants.

Editing `include/secrets.h` alone does not change the build. The project README's claim that the build reads `secrets.h` and fails without it does not match the source. To configure the current build, edit the constants in `src/main.cpp` locally.

## 4. Behaviour

```mermaid
flowchart TD
    A["setup()\nSerial at 115200"] --> B["Configure GPIO 5 and 18 as outputs\nset relays off"]
    B --> C["dht.begin()"]
    C --> D["Connect to Wi-Fi\nup to 20 s"]
    D --> E["loop()"]
    E --> F{"Wi-Fi connected?"}
    F -- "No" --> G["Reconnect"]
    F -- "Yes" --> H{"Sensor interval elapsed?"}
    G --> H
    H -- "Yes" --> I["Read DHT11 and LDR"]
    I --> J{"DHT values valid?"}
    J -- "No" --> K["Skip sensor POST"]
    J -- "Yes" --> L["POST /api/sensors/readings/"]
    H -- "No" --> M{"Device interval elapsed?"}
    K --> M
    L --> M
    M -- "Yes" --> N["GET /api/device/desired/"]
    N --> O{"Valid booleans?"}
    O -- "Yes" --> P["Write GPIO 5 and 18\nPOST /api/device/report/"]
    O -- "No" --> Q["Leave outputs unchanged"]
    M -- "No" --> E
    P --> E
    Q --> E
```

- **Timing:** sensor and device intervals are `2000` ms. Wi-Fi connect timeout is `20` seconds. Each HTTP request uses a `5` second connect and request timeout.
- **Sensors:** temperature and humidity come from the DHT11; light is a raw `analogRead()` on GPIO 32. A `NaN` DHT read skips the whole sensor POST.
- **Control:** every successful desired-state GET writes both relay GPIOs and reports, even if the values are unchanged.
- **State:** the reported value is what the firmware wrote to the GPIO, not a measurement of the relay or load.
- **No queue or persistence:** readings generated while offline are lost; at boot the outputs are initialized off until the next successful poll.

The loop is cooperative and sequential. Synchronous HTTP calls can block sensor and control work for seconds.

## 5. GPIO assignments

| Function | GPIO |
|---|---:|
| DHT11 data | 4 |
| LDR analogue input | 32 |
| Light relay | 5 |
| Fan relay | 18 |

These are software definitions; physical wiring and relay polarity are not verified. See [Hardware](../hardware/README.md).

## 6. Build, upload and monitor

From `firmware/HomePilot/`, with PlatformIO installed:

```bash
pio run                  # build
pio run -t upload        # flash the board
pio device monitor       # serial monitor at 115200
```

With an explicit port:

```bash
pio run -t upload --upload-port COM4
pio device monitor --port COM4 --baud 115200
```

In VS Code, install the PlatformIO IDE extension, open `firmware/HomePilot/`, and use the Build, Upload and Serial Monitor toolbar buttons.

A first build downloads the platform, framework and libraries into `.pio/`, which is ignored by Git. If a build behaves inconsistently, delete `.pio/` and rebuild.

## 7. Troubleshooting

| Symptom | Likely cause | Check |
|---|---|---|
| `pio` not found | PlatformIO Core not installed | Install the VS Code extension or `pip install platformio` |
| Missing `DHT.h` or `ArduinoJson.h` | Dependencies not resolved | Reopen the project, rebuild, or delete `.pio/` |
| Upload cannot open the port | Wrong port, cable or driver | Check Device Manager / `/dev`; use a USB data cable |
| Upload times out | Board not in bootloader mode | Hold **BOOT** while starting the upload |
| No serial output | Wrong baud or port | Use `115200` and the port shown after upload |
| Wi-Fi never connects | Wrong credentials or 5 GHz network | Check `src/main.cpp`; use 2.4 GHz |
| HTTP fails after Wi-Fi connects | Backend on loopback, wrong LAN IP, firewall or port | Start Django on `0.0.0.0:8000`; use the computer's LAN IP |
| `secrets.h` edits have no effect | File not included by `main.cpp` | Edit the constants in `src/main.cpp` |
| Relay works inverted | Active-LOW module | Verify polarity and swap `RELAY_ON`/`RELAY_OFF` |

## 8. Related documentation

- [Architecture](../architecture/README.md)
- [Hardware](../hardware/README.md)
- [Setup](../setup/README.md)
- [Documentation index](../README.md)
