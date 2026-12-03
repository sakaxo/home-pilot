# HomePilot

**An end-to-end IoT environmental monitoring and remote device control system.**

HomePilot is a practical engineering project that integrates physical hardware, embedded firmware, a backend service, a database and a web application into one working system. An ESP32 reads temperature, humidity and ambient light, sends the readings to a Django API, and switches a light and a fan when asked to from a browser dashboard.

The project was built to explore what a complete IoT system requires across the hardware/software boundary: sensor acquisition, embedded networking, API design, persistence, state synchronisation, a user interface, and the practical limits of an open-loop prototype.

> **Status:** the system is implemented in source and assembled in the repository photographs. This documentation was written by inspecting the code and assets; the firmware was not compiled, the backend and frontend were not run, and the physical wiring was not verified. Claims are labelled accordingly throughout.

## 1. What the system does

| Capability | How it works |
|---|---|
| **Monitor the room** | The ESP32 reads a DHT11 (temperature and humidity) and an LDR (ambient light) about every two seconds and posts the values to Django. |
| **View live conditions** | The Next.js dashboard shows the current value and recent history for each sensor, refreshing from the API. |
| **Control two outputs** | A user requests the light or fan state in the dashboard. The ESP32 polls the requested state, drives two relay outputs, and reports the state it applied. |
| **Keep an audit of readings** | Django stores every sensor post as an append-only row in SQLite. |
| **Distinguish requested from applied** | The device stores the desired state and the last reported state separately; the dashboard shows both. |

The system is deliberately small: one room, one controller, one database and one dashboard. That scope keeps the integration visible.

## 2. System at a glance

```mermaid
flowchart LR
    subgraph Physical["Physical hardware"]
        DHT["DHT11\nGPIO 4"]
        LDR["LDR module\nGPIO 32"]
        ESP["ESP32"]
        RELAY["2-channel relay\nGPIO 5 and 18"]
        LIGHT["LED light"]
        FAN["DC fan"]
        DHT --> ESP
        LDR --> ESP
        ESP --> RELAY
        RELAY --> LIGHT
        RELAY --> FAN
    end

    subgraph Network["Wi-Fi / HTTP"]
        WIFI["Local network"]
    end

    subgraph Server["Django backend"]
        API["REST API"]
        DB[("SQLite")]
        API <--> DB
    end

    subgraph Client["Browser"]
        UI["Next.js dashboard"]
    end

    ESP <-->|"HTTP + JSON"| WIFI
    WIFI <--> API
    UI <-->|"HTTP + JSON"| API
```

The ESP32 and the dashboard are independent clients of the same API. The browser never connects to the ESP32, and the device does not serve a web page. All device communication is initiated by the ESP32.

Two workflows define the system:

- **Monitoring:** sensors → ESP32 → Django → SQLite → dashboard.
- **Control:** dashboard → Django → ESP32 → relay outputs → light and fan.

The detailed diagrams are in [docs/architecture](docs/architecture/README.md).

## 3. Hardware

| Component | Role |
|---|---|
| ESP32 development board | Main controller: Wi-Fi, sensor input, relay outputs |
| DHT11 temperature and humidity module | Environmental sensing |
| LDR ambient-light module | Raw light-level sensing on an ADC pin |
| 2-channel relay module | Low-voltage switching of the light and fan circuits |
| LED bulb and holder | Controlled lighting load |
| DC fan | Controlled ventilation load |

| ESP32 | DHT11 | LDR |
|---|---|---|
| ![ESP32 development board](docs/images/components/esp32-38pins.png) | ![DHT11 module](docs/images/components/dht11-temperature-and-humidity-modul-14197-17-B.jpg) | ![LDR module](docs/images/components/ldr.jpg) |

| Relay module | LED bulb | DC fan |
|---|---|---|
| ![Relay module](docs/images/components/relay.webp) | ![LED bulb](docs/images/components/LEDbulb_A65_E27_FR_P1-SPP.webp) | ![DC fan](docs/images/components/dc-fun.jpg) |

The firmware assigns DHT11 data to **GPIO 4**, LDR output to **GPIO 32**, the light relay to **GPIO 5** and the fan relay to **GPIO 18**. Relays are assumed **active HIGH**. These are software definitions; the physical wiring and relay polarity are **not verified**. See [docs/hardware](docs/hardware/README.md).

### Assembled prototype

![HomePilot prototype](<docs/images/prototype/hompilot setup.jpg>)

*Repository photograph of the assembled prototype. It shows that a build exists; it is not a schematic or an electrical verification.*

## 4. Dashboard

![HomePilot dashboard](<docs/images/dashboard/Screenshot 2026-11-22 224131.png>)

*Dashboard capture from the repository. Screenshots reflect the database state at capture time.*

| Capture 2 | Capture 3 |
|---|---|
| ![Dashboard capture 2](<docs/images/dashboard/Screenshot 2026-11-22 224152.png>) | ![Dashboard capture 3](<docs/images/dashboard/Screenshot 2026-11-22 224209.png>) |

*Additional dashboard captures from the repository. Page content depends on the database state at capture time.*

## 5. Technology

| Layer | Choice | Why it fits the prototype |
|---|---|---|
| Device | ESP32, Arduino framework, PlatformIO | Built-in Wi-Fi, enough GPIO for the sensors and relays, and a mature toolchain |
| Firmware libraries | Adafruit DHT sensor library, ArduinoJson | Reliable DHT11 reads and lightweight JSON parsing |
| Backend | Django 6.1 + Django REST Framework | Clear ORM, migrations and explicit API views for a small HTTP service |
| Database | SQLite | Zero-configuration persistence for a single-room prototype |
| Frontend | Next.js 16.4 + React 19.3, Tailwind CSS 4 | App Router pages, client polling and a component-based UI |
| Transport | HTTP + JSON polling | Simple to implement on the ESP32; no broker or WebSocket service to operate |

## 6. Engineering decisions and challenges

**Decisions**

- **HTTP polling instead of MQTT or WebSockets.** The ESP32 polls the desired state and posts readings on a timer. This keeps the device simple and avoids an extra service, at the cost of some latency and repeated requests.
- **One room device rather than per-device rows.** The light and fan live on a single `Device` record, so the API needs no device identifier.
- **Desired and reported state are separate.** The backend stores what the dashboard requested and what the firmware last said it applied. A missing report is `null` ("not reported yet"), not "off".
- **Explicit DRF `APIView` classes.** The API surface is small and readable, with no viewsets or routers.
- **PlatformIO for firmware.** Board, framework and library declarations live in `firmware/HomePilot/platformio.ini`, so the build is reproducible without IDE-specific setup.

**Integration challenges visible in the repository**

- The device schema evolved from per-device rows to one room device. The `revision`/`reported_revision` handshake was removed by migration `0004`, but stale references remain in the backend README, tests and comments.
- The backend address and port are configured separately in Django, Next.js and the firmware. Port `8000` is the intended development port, while the frontend fallback and firmware source still contain `9000`.
- Firmware configuration is compiled into `src/main.cpp`. A local `secrets.h` exists but is not wired into the build, so editing it alone does not change the firmware.
- Relay control is open-loop. The reported state says what the firmware wrote to a GPIO, not whether the bulb or fan actually operated.
- A device reboot briefly resets the outputs until the next successful poll.

## 7. Project status

| Area | State |
|---|---|
| Backend API and database schema | Implemented in source; migrations through `0004`; not run during this documentation pass |
| Frontend pages and API client | Implemented in source; not installed, built or run |
| Firmware | Implemented as a PlatformIO project; not compiled or uploaded |
| Hardware assembly | Photographed; wiring, ratings and relay polarity not verified |
| Automated tests | Backend test suite present but stale in places; no frontend or firmware tests |
| Hosted deployment | Not configured; the repository describes a local development arrangement |

**Access model:** the API accepts anonymous requests over plain HTTP, which suits the trusted local prototype; the repository does not configure the system for an untrusted network.

**Other limitations:** no local queue or retry, no physical output feedback, no pinned PlatformIO platform version, and incomplete documentation in the component READMEs.

These are properties of the current prototype, not defects introduced by the documentation. Possible improvements and verification steps are listed in [docs/README.md](docs/README.md#status-and-next-steps).

## 8. Quick start

A full guide is in [docs/setup](docs/setup/README.md). The short version:

```bash
# Backend (port 8000)
cd backend
python -m venv venv
# activate the environment
pip install -r requirements.txt
python manage.py migrate
python manage.py runserver 0.0.0.0:8000

# Frontend (separate terminal)
cd web
npm install
# set NEXT_PUBLIC_API_BASE_URL=http://127.0.0.1:8000 in .env.local
npm run dev

# Firmware (firmware/HomePilot, with PlatformIO installed)
pio run
pio run -t upload
pio device monitor
```

The ESP32 must target the development computer's reachable LAN address, not `localhost`. Set the Wi-Fi credentials and the three API URLs in `firmware/HomePilot/src/main.cpp` before building. Do not commit real credentials.

## 9. Repository layout

```text
HomePilot/
├── backend/                 Django project and REST API
├── web/                     Next.js dashboard
├── firmware/HomePilot/      PlatformIO ESP32 firmware
├── docs/                    Documentation and project images
└── README.md                This overview
```

## 10. Documentation

| Document | What it covers |
|---|---|
| [Documentation index](docs/README.md) | How the docs are organised, status and next steps |
| [Architecture](docs/architecture/README.md) | System architecture, monitoring and control workflows, deployment shape |
| [Hardware](docs/hardware/README.md) | Components, pin connections, wiring and safety status |
| [Firmware](docs/firmware/README.md) | ESP32 behaviour, configuration, PlatformIO build and upload |
| [Setup](docs/setup/README.md) | Backend, frontend, firmware, network and full-system startup |

The editable Mermaid sources for the diagrams are in [`docs/images/diagrams/`](docs/images/diagrams/). Component and dashboard images are repository assets under [`docs/images/`](docs/images/).
