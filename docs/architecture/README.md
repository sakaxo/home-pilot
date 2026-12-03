# HomePilot System Architecture

## 1. Overview

I designed HomePilot as a practical end-to-end Internet of Things (IoT) system that integrates physical hardware, embedded firmware, backend services, database storage and a web-based application.

The project demonstrates how these components can work together to support environmental monitoring and remote control of physical devices through a central backend.

HomePilot is organised into four main layers:

- **Physical layer:** Environmental sensors, relay outputs and connected electrical devices.
- **Embedded layer:** An ESP32 development board responsible for sensor acquisition, network communication and device control.
- **Backend layer:** A Django REST API and SQLite database for processing, storing and serving system data.
- **Application layer:** A Next.js web application, built with React, for monitoring environmental conditions and controlling connected devices.

The system uses one ESP32, one Django backend service, one SQLite database and one Next.js dashboard. The emphasis is on the integration of these components into a functional system rather than the scale of the deployment.

## 2. Overall System Architecture

The architecture separates physical device interaction from application-level monitoring and control. Both the ESP32 and the Next.js dashboard communicate with the Django backend through HTTP requests and JSON responses.

```mermaid id="i8iywc"
flowchart LR
    subgraph Physical["Physical Layer"]
        DHT["DHT11 Temperature and Humidity Sensor"]
        LDR["LDR Ambient-Light Module"]
        ESP["ESP32 Development Board"]
        RELAY["Relay Module Outputs"]
        LOAD["LED Lighting and DC Fan"]
    end

    subgraph Network["Network Layer"]
        WIFI["Wi-Fi Local Area Network"]
    end

    subgraph Server["Backend Layer"]
        API["Django REST API"]
        DB[("SQLite Database")]
    end

    subgraph Client["Application Layer"]
        UI["Next.js Dashboard (React)"]
    end

    DHT -->|"Digital data · GPIO 4"| ESP
    LDR -->|"Analogue light level · GPIO 32"| ESP
    ESP -->|"Relay control · GPIO 5 and GPIO 18"| RELAY
    RELAY -->|"Switched output"| LOAD

    ESP <-->|"HTTP and JSON"| WIFI
    WIFI <-->|"HTTP and JSON"| API
    API <-->|"Django ORM"| DB
    UI <-->|"HTTP and JSON"| API
```

_Figure 1: Overall HomePilot system architecture._

Editable diagram: `docs/images/diagrams/overall-architecture.mmd`

The ESP32 and the dashboard operate as separate clients of the Django API. The browser does not communicate directly with the ESP32, and the ESP32 does not host the web interface. Instead, the device initiates its own requests to the backend, while the dashboard uses the same backend to retrieve monitoring data and submit device-control requests.

This architecture provides a central point for managing communication between the physical and application layers.

## 3. System Component Responsibilities

| Component          | Responsibility within HomePilot                                                                                                                             |
| ------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Sensors and relays | The DHT11 measures temperature and humidity, the LDR module provides an ambient-light reading, and the relay module switches the lighting and fan circuits. |
| ESP32 firmware     | Reads the sensors, submits readings, retrieves desired device states, controls the relay GPIOs, reports applied states and manages Wi-Fi connectivity.      |
| Django REST API    | Receives and processes sensor readings, manages desired and reported device states, and provides data to the ESP32 and dashboard.                           |
| SQLite database    | Stores sensor-reading history and the room-device state record.                                                                                             |
| Next.js dashboard  | Displays current environmental conditions and historical readings, allows users to request device-state changes, and presents desired and reported states.  |

Each component performs a specific role, but the functionality of HomePilot depends on their coordinated operation.

## 4. Environmental Monitoring Workflow

The monitoring workflow describes how HomePilot collects environmental information and makes it available through the web dashboard.

```mermaid id="2it0qv"
sequenceDiagram
    autonumber
    participant S as DHT11 and LDR
    participant E as ESP32
    participant D as Django API
    participant DB as SQLite
    participant UI as Next.js Dashboard

    loop Sensor cycle · approximately every 2 seconds
        E->>S: Read temperature, humidity and light
        S-->>E: Return sensor values
        E->>D: POST /api/sensors/readings/
        D->>DB: Insert SensorReading record
        D-->>E: 201 Created
    end

    loop Dashboard polling · every 2 seconds
        UI->>D: GET /api/sensors/readings/?limit=30
        D->>DB: Retrieve current values and recent history
        D-->>UI: Return grouped JSON response
    end
```

_Figure 2: Environmental monitoring and data retrieval workflow._

Editable diagram: `docs/images/diagrams/monitoring-workflow.mmd`

The monitoring process begins with the DHT11 and LDR sensors connected to the ESP32. The firmware reads temperature, humidity and ambient-light measurements at approximately two-second intervals.

The ESP32 then sends the collected readings to the Django backend using an HTTP POST request to:

`/api/sensors/readings/`

The backend processes the incoming data and stores each accepted reading as a new `SensorReading` record in the SQLite database.

This creates an append-only sensor history, allowing the dashboard to present both current environmental conditions and recent readings.

The Next.js dashboard independently requests monitoring data from the backend using:

`/api/sensors/readings/?limit=30`

The API returns grouped information for temperature, humidity and light. Each group includes the current reading, its timestamp and recent historical values.

Where no reading is available for a particular measurement, the API returns `null` rather than presenting an artificial value. If the DHT11 produces an invalid reading, represented by `NaN`, the firmware skips the sensor submission for that cycle.

This workflow demonstrates the movement of environmental data from physical sensors through embedded processing and backend storage to a user-facing application.

## 5. Remote Device-Control Workflow

HomePilot supports remote control of connected devices through the Next.js dashboard.

The user can request changes to the lighting and fan states without interacting directly with the ESP32 or relay module.

```mermaid id="3mezpj"
sequenceDiagram
    autonumber
    participant U as User
    participant UI as Next.js Dashboard
    participant D as Django API
    participant DB as SQLite
    participant E as ESP32
    participant R as Relay Outputs
    participant L as Light and Fan

    U->>UI: Select ON or OFF
    UI->>D: PATCH /api/device/ with light_state or fan_state
    D->>DB: Save requested state
    D-->>UI: Return desired and reported states

    loop Device polling · approximately every 2 seconds
        E->>D: GET /api/device/desired/
        D-->>E: Return light_state and fan_state
        E->>R: Write GPIO 5 and GPIO 18
        E->>D: POST /api/device/report/
        D->>DB: Save reported states
        D-->>E: 200 OK
    end

    loop Dashboard polling · every 2 seconds
        UI->>D: GET /api/device/
        D-->>UI: Return desired and reported states
    end
```

_Figure 3: Remote device-control workflow._

Editable diagram: `docs/images/diagrams/device-control-workflow.mmd`

The process begins when a user selects an ON or OFF state for the lighting or fan through the dashboard.

The Next.js application sends a PATCH request to:

`/api/device/`

The request contains the relevant device-state field, either `light_state` or `fan_state`. Django stores the requested state and makes it available to the ESP32 through the desired-state endpoint:

`/api/device/desired/`

The ESP32 periodically polls this endpoint, retrieves the latest requested states and writes the corresponding values to its relay-control GPIO pins.

After applying the requested output values, the firmware sends a report to:

`/api/device/report/`

The backend stores the reported states, making them available to the dashboard.

This polling-based arrangement allows the dashboard and ESP32 to communicate indirectly through the backend without requiring a direct connection between the browser and the physical device.

## 6. Desired State and Reported State

An important architectural decision in HomePilot is the separation of desired device states from reported device states.

These represent two different stages of the control process.

| Term                  | Meaning                                                                                                                                              |
| --------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| Desired state         | The state requested through the dashboard, represented by `light_state` and `fan_state`.                                                             |
| Reported state        | The last state reported by the firmware after writing the corresponding GPIO values, represented by `reported_light_state` and `reported_fan_state`. |
| Null reported state   | Indicates that the firmware has not yet submitted a report. It is different from an OFF state.                                                       |
| Relay output          | The GPIO signal written by the firmware to control the relay module.                                                                                 |
| Physical device state | The actual operating condition of the connected bulb or fan.                                                                                         |

Maintaining desired and reported states separately allows HomePilot to represent the difference between a user's request and the state last reported by the embedded controller.

For example, when a user requests that the fan be switched ON, the backend first records the desired state. The ESP32 retrieves that request, applies the corresponding GPIO output and subsequently reports the value it applied.

The system does not use independent feedback sensors to confirm that the relay contact physically switched or that the connected bulb or fan actually operated. Therefore, a reported state represents the output value applied by the firmware rather than independent confirmation of the physical device's operation.

The current implementation stores these states separately without a revision or acknowledgement counter. This keeps the control mechanism centred on the desired and reported state fields.

## 7. Network and Deployment Architecture

HomePilot uses Wi-Fi as its communication medium between the ESP32 and the computer or server hosting the Django backend.

The architecture supports local development and provides a foundation for possible hosted deployment.

### 7.1 Local Development Environment

The local development arrangement uses a computer to host the Django backend and SQLite database. The ESP32 and browser access the backend through the local network.

```text id="2i9zif"
                  Wi-Fi Network
                       |
             +---------+---------+
             |                   |
          ESP32                Computer
       (Monitoring             |
        and Control)      Django Backend
                               |
                            SQLite
                               |
                         Next.js Dashboard
                            (Browser)
```

_Figure 4: HomePilot local development deployment._

The main configuration considerations are:

- Django is intended to run on port `8000`.
- The development server must listen on a network-accessible interface, such as `0.0.0.0`, when the ESP32 needs to reach it over the LAN.
- The ESP32 must use the computer's reachable LAN IP address or hostname. It must not use `localhost` or `127.0.0.1` as the backend address.
- The Next.js dashboard is served locally at `http://localhost:3000` in the development setup.
- The frontend communicates with Django through `NEXT_PUBLIC_API_BASE_URL`.
- Django's CORS configuration permits the local frontend origins `http://localhost:3000` and `http://127.0.0.1:3000`.

The computer's LAN address is the address the ESP32 uses to reach the backend. Its availability depends on the network configuration, firewall rules and the computer's current IP address.

The firmware communicates with the backend over HTTP in the current local prototype.

The backend address and port must be consistent across the firmware, frontend and Django configuration. The intended development port is `8000`. Any legacy `9000` references in existing local configuration should be reconciled when configuring the running environment.

See the [Setup Guide](../setup/README.md) for the practical configuration instructions.

### 7.2 Hosted Deployment Considerations

The current HomePilot development arrangement uses a locally hosted Django backend. A hosted deployment would move Django to a remotely accessible server, allowing the ESP32 and dashboard to communicate with it outside the local development network.

Such a deployment would require an appropriate production application server, reverse proxy, HTTPS configuration, production database and suitable host and origin settings.

These are considerations for extending the current architecture rather than components of the existing local deployment.

The current prototype accepts anonymous API requests over HTTP within its local network arrangement. This reflects the project's intended prototype scope.

## 8. Key Architectural and Engineering Decisions

Several decisions shaped the design and implementation of HomePilot.

### 8.1 HTTP Polling for Communication

I used periodic HTTP requests between the ESP32, Django backend and Next.js dashboard.

The ESP32 periodically submits sensor readings and retrieves requested device states. The dashboard also periodically retrieves the latest environmental and device information.

This approach keeps the communication architecture straightforward and avoids the additional infrastructure required by an MQTT broker or WebSocket service.

The trade-off is that updates are not instantaneous. Their delivery depends on polling intervals and network response times.

### 8.2 Centralised Backend Communication

Both the ESP32 and the dashboard communicate through the Django backend.

This keeps the application and embedded layers independent of one another and provides a common location for processing, storing and retrieving system information.

### 8.3 Single-Room Device Model

The current implementation represents the lighting and fan through a single room-device record. Their requested and reported states are maintained as fields within that record.

This reflects the single-room scope of the prototype without introducing unnecessary device-management complexity.

### 8.4 Separate Desired and Reported States

Separating requested states from firmware-reported states provides a clearer representation of the control process and allows the dashboard to display the two values independently.

### 8.5 Django REST Framework APIViews

I used explicit Django REST Framework `APIView` classes to implement the required API operations. This provides direct control over the monitoring and device-control endpoints without introducing an extensive router-generated CRUD structure.

### 8.6 SQLite Database

SQLite provides a lightweight database for the project's sensor history and device-state information. It supports the requirements of the current single-room prototype without requiring a separate database server.

### 8.7 PlatformIO Firmware Environment

The ESP32 firmware uses PlatformIO. The board configuration, framework and required libraries are declared in `platformio.ini`, providing a project-based firmware development environment.

### 8.8 Next.js Web Application

I used Next.js as the frontend framework for the HomePilot dashboard. Built on React, it provides the application layer through which users interact with the system, view environmental readings and submit device-control requests.

The frontend communicates with the Django REST API rather than directly accessing the ESP32 or SQLite database.

## 9. Engineering Challenges and Considerations

The development of HomePilot involved several practical integration considerations.

### 9.1 Maintaining Consistency as the System Evolved

The device data model evolved from an arrangement based on individual device records to a single room-device record. The earlier revision-based state acknowledgement mechanism was also removed.

The current implementation uses the desired and reported state fields without revision counters. Maintaining consistency between the database structure, API responses, firmware and dashboard is therefore an important part of the system's evolution.

### 9.2 Coordinating Network Configuration

The ESP32, backend and frontend must communicate using compatible backend addresses and ports.

In local development, the computer's LAN address must be reachable by the ESP32. The frontend must also use the correct backend base URL.

This makes network configuration an important part of integrating the embedded and application layers.

### 9.3 Managing Firmware Configuration

The firmware requires Wi-Fi and backend connection details to communicate with the Django service. These values are part of the firmware configuration and must correspond to the environment in which the system is running.

### 9.4 Interpreting Device-State Reports

The reported device state reflects the GPIO value written by the firmware. It does not independently measure the physical operation of the connected electrical device.

Recognising this distinction is important when evaluating the system's remote-control functionality.

### 9.5 Network Availability and Communication

The monitoring and control workflows depend on network communication between the ESP32 and backend. The device needs a reachable backend address, an available network connection and an accessible backend port.

The firmware also uses sequential synchronous HTTP operations, which means a slow network response can delay subsequent monitoring and control operations.

These considerations demonstrate that successful IoT integration involves more than connecting sensors and actuators. It also requires coordinating communication, data management and application behaviour across the different system layers.

## 10. Summary

The HomePilot architecture integrates physical sensing and device control with embedded processing, backend services, persistent data storage and a Next.js web application.

The monitoring workflow demonstrates how environmental information moves from physical sensors to the web dashboard. The control workflow demonstrates how user requests travel through the backend to the ESP32, which applies the requested output states through its relay-control GPIOs.

By bringing these components together, I developed a practical system that demonstrates the engineering involved in integrating hardware and software into a complete IoT application.

The architecture also provides a foundation for evaluating the design decisions, integration processes, implementation challenges and limitations encountered during the development of an end-to-end system.

## 11. Related Documentation

- [Hardware Documentation](../hardware/README.md)
- [Firmware Documentation](../firmware/README.md)
- [Setup Guide](../setup/README.md)
- [Documentation Index](../README.md)
