# Architecture

HomePilot is a small end-to-end IoT system: one ESP32, one Django service, one SQLite database and one dashboard. Its value is in how those parts fit together, not in the size of the deployment.

## 1. System diagram

```mermaid
flowchart LR
    subgraph Physical["Physical layer"]
        DHT["DHT11 temperature and humidity sensor"]
        LDR["LDR ambient-light module"]
        ESP["ESP32 development board"]
        RELAY["Relay module outputs"]
        LOAD["LED lighting and DC fan"]
    end

    subgraph Network["Local network"]
        WIFI["Wi-Fi LAN"]
    end

    subgraph Server["Django backend host"]
        API["Django REST API"]
        DB[("SQLite database")]
    end

    subgraph Client["Browser"]
        UI["Next.js / React dashboard"]
    end

    DHT -->|"digital data, GPIO 4"| ESP
    LDR -->|"analogue light level, GPIO 32"| ESP
    ESP -->|"relay control, GPIO 5 and GPIO 18"| RELAY
    RELAY -->|"switched output"| LOAD
    ESP <-->|"HTTP and JSON"| WIFI
    WIFI <-->|"HTTP and JSON"| API
    API <-->|"Django ORM"| DB
    UI <-->|"HTTP and JSON"| API
```

Editable source: [`overall-architecture.mmd`](../images/diagrams/overall-architecture.mmd).

The ESP32 and the dashboard are separate clients of the same API. The browser never connects to the ESP32, and the ESP32 does not serve a web page. The device initiates all of its own communication; the backend never connects to it.

## 2. Responsibilities

| Part | What it does |
|---|---|
| **Sensors and relays** | The DHT11 measures temperature and humidity, the LDR measures ambient light, and the relay module switches the light and fan circuits. |
| **ESP32 firmware** | Reads the sensors, posts readings, polls the desired state, writes the relay GPIOs, reports the applied state, and reconnects Wi-Fi. |
| **Django API** | Validates and stores readings, stores the desired and reported device state, and serves both clients. |
| **SQLite** | Persists the append-only sensor history and the single room-device row. |
| **Next.js dashboard** | Displays current conditions and history, lets the user request output states, and shows requested versus reported state. |

## 3. Monitoring workflow

```mermaid
sequenceDiagram
    autonumber
    participant S as DHT11 and LDR
    participant E as ESP32
    participant D as Django API
    participant DB as SQLite
    participant UI as Dashboard

    loop Sensor cycle, approximately every 2 seconds
        E->>S: Read temperature, humidity and light
        S-->>E: Values, or NaN for a failed DHT11 read
        E->>D: POST /api/sensors/readings/
        D->>DB: INSERT one SensorReading row
        D-->>E: 201 Created
    end

    loop Dashboard poll, every 2 seconds
        UI->>D: GET /api/sensors/readings/?limit=30
        D->>DB: Query the latest values and recent history
        D-->>UI: Grouped JSON with current value and history
    end
```

Editable source: [`monitoring-workflow.mmd`](../images/diagrams/monitoring-workflow.mmd).

The sensor path is **append-only**: each successful post creates a new row. The dashboard receives three groups (temperature, humidity, light), each with a current value, timestamp and recent history. A group with no data reports `null`, not a fake value. A failed DHT11 read suppresses the whole sensor post for that cycle.

## 4. Control workflow

```mermaid
sequenceDiagram
    autonumber
    participant U as User
    participant UI as Dashboard
    participant D as Django API
    participant DB as SQLite
    participant E as ESP32
    participant R as Relay outputs
    participant L as Light and fan

    U->>UI: Select on or off
    UI->>D: PATCH /api/device/ with light_state or fan_state
    D->>DB: Save the requested state
    D-->>UI: 200 OK with desired and reported fields

    loop Device poll, approximately every 2 seconds
        E->>D: GET /api/device/desired/
        D-->>E: light_state and fan_state
        E->>R: Write GPIO 5 and GPIO 18
        E->>D: POST /api/device/report/
        D->>DB: Save the reported states
        D-->>E: 200 OK
    end

    loop Dashboard poll, every 2 seconds
        UI->>D: GET /api/device/
        D-->>UI: Desired and reported states
    end
```

Editable source: [`device-control-workflow.mmd`](../images/diagrams/device-control-workflow.mmd).

The firmware writes both relay outputs and reports after every successful desired-state poll, even when the values have not changed. The report says which value the firmware wrote to each GPIO. It is **not** independent evidence that the relay contact closed or that the bulb or fan operated.

## 5. Desired vs reported state

| Term | Meaning |
|---|---|
| **Desired state** | What the dashboard requested: `light_state`, `fan_state` |
| **Reported state** | What the firmware last said it applied: `reported_light_state`, `reported_fan_state` |
| **`null` reported state** | The hardware has not reported yet; this is different from “off” |
| **Relay output** | The GPIO voltage written by the firmware |
| **Physical device** | The actual bulb or fan operation, which the system does not sense |

The desired and reported values are stored separately, so the dashboard can show that a request has not yet been applied. There is no revision or acknowledgement counter in the current schema; migration `0004` removed the old `revision` and `reported_revision` fields. Some backend comments, tests and README text still refer to that removed protocol.

## 6. Deployment shape

### Local development (current configuration)

```text
ESP32 ── Wi-Fi ──┐
                 ├── Django development server ── SQLite
Browser ─────────┘
```

- Django runs on the development computer, intended on port **8000**, bound to `0.0.0.0` so the ESP32 can reach it over the LAN.
- The ESP32 uses the computer's reachable LAN address, not `localhost` or `127.0.0.1`.
- The browser loads the dashboard from `http://localhost:3000` and calls the API at `NEXT_PUBLIC_API_BASE_URL`.
- CORS allows only `http://localhost:3000` and `http://127.0.0.1:3000`.
- The firmware uses plain HTTP; there is no TLS, queue, broker or cloud dependency.

The repository also contains port `9000` in the frontend code fallback, the local `.env.local` and the firmware source. The intended documentation port is `8000`; see [Setup](../setup/README.md#2-choose-the-backend-port).

### Hosted backend (not implemented)

A hosted deployment would move Django off the local computer and make it reachable by the ESP32 over the Internet or a private WAN. That is a design option, not an existing environment. It would require a production application server and reverse proxy, HTTPS and certificate handling, restricted host and origin settings, a production database, and a considered access-control design. None of that is configured in the repository.

The current API accepts anonymous requests. That is suitable for the trusted local prototype and is described here as the current access model, not as a defect or a required feature.

## 7. Key decisions

- **Polling over push.** The ESP32 polls every couple of seconds and the dashboard polls the same way. This avoids running an MQTT broker or WebSocket service, in exchange for some latency and repeated requests.
- **One room, one device row.** The light and fan are fields on a single `Device`, so the API needs no device identifier.
- **Separate desired and reported state.** The user's request and the firmware's acknowledgement are stored independently.
- **Explicit DRF views.** The API surface is a handful of `APIView` classes, not a router-generated CRUD set.
- **SQLite.** The prototype needs no database server; a single file is enough for the read/write volume.
- **PlatformIO.** The firmware board, framework and libraries are declared in `platformio.ini`, so the build does not depend on an Arduino IDE installation.

## 8. Integration challenges

- **Schema evolution.** The device model changed from per-device rows to one room device, and the revision handshake was removed. Stale references remain in tests, comments and the backend README.
- **Configuration spread.** The backend address and port appear in Django, Next.js and the firmware. A change in one place does not update the others.
- **Firmware configuration.** Credentials and API URLs are compiled into `src/main.cpp`; the local `include/secrets.h` is not included by the build.
- **Open-loop outputs.** The system reports the GPIO value it wrote, not the physical result.
- **Network assumptions.** The device needs a route to the backend, a firewall that permits the port, and a stable host address.

## 9. Related documentation

- [Hardware](../hardware/README.md)
- [Firmware](../firmware/README.md)
- [Setup](../setup/README.md)
- [Documentation index](../README.md)
