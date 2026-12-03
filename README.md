# HomePilot

**An End-to-End IoT Environmental Monitoring and Remote Device Control System**

HomePilot is an Internet of Things (IoT) project developed to explore the design, implementation and integration of a complete connected system, bringing together embedded hardware, firmware, backend services and a web-based user interface.

The system uses an ESP32 microcontroller to collect environmental data, communicate with a Django-based backend and execute remote device-control commands. A React web application provides an interface for monitoring environmental conditions and controlling connected electrical devices.

HomePilot was developed as a practical exploration of what it takes to build a functional end-to-end IoT system, from physical hardware and embedded programming to server-side processing, data management and user interaction.

---

## 1. Project Overview

HomePilot brings together three major software and hardware components:

- **Embedded system:** An ESP32-based device that reads environmental sensors, communicates over Wi-Fi and controls connected devices through relay outputs.
- **Backend:** A Django-based application responsible for receiving sensor readings, managing device commands, processing requests and storing application data.
- **Web application:** A React-based interface through which users can view environmental readings and remotely control connected devices.

The project demonstrates how these components can work together as one integrated system.

### Project Objectives

The main objectives of HomePilot are to:

- Develop a functional IoT prototype using an ESP32 microcontroller.
- Collect environmental measurements using connected sensors.
- Transmit sensor readings to a backend application over a wireless network.
- Store and retrieve sensor data through backend services.
- Provide a web interface for environmental monitoring.
- Enable remote control of connected electrical devices.
- Establish communication between the web application, backend and physical hardware.
- Explore the practical challenges involved in developing and integrating an end-to-end IoT system.

## 2. Key Features

### Environmental Monitoring

HomePilot collects environmental measurements using connected sensors, including:

- Temperature measurement.
- Relative humidity measurement.
- Ambient light-level measurement.

The ESP32 reads the sensor values and transmits them to the backend for processing and storage.

### Remote Device Control

The system supports remote control of connected devices through the web application.

The current firmware implements control for:

- A lighting device.
- A DC cooling fan.

The ESP32 retrieves the desired device states from the backend and applies the corresponding relay outputs. It subsequently reports the applied states to the backend.

### Web-Based Dashboard

The web application provides the user-facing interface for interacting with the system.

Its intended capabilities include:

- Viewing environmental readings.
- Monitoring connected device states.
- Sending remote device-control commands.
- Accessing information made available by the backend.

### Wireless Communication

The ESP32 uses Wi-Fi to communicate with the Django backend. The current firmware uses HTTP requests and JSON payloads for sensor transmission, device-state retrieval and device-state reporting.

## 3. System Architecture

HomePilot follows an integrated hardware-to-application architecture.

The main components are:

| Component | Technology | Responsibility |
|---|---|---|
| Microcontroller | ESP32 | Sensor acquisition, wireless communication and relay control |
| Temperature and humidity sensor | DHT11 | Environmental temperature and humidity measurements |
| Light sensor | LDR module | Ambient light-level readings |
| Switching hardware | Relay module(s) | Electrical switching of connected devices |
| Backend | Django / Django REST Framework | API services, application logic and data management |
| Frontend | React | Monitoring dashboard and device-control interface |
| Communication | Wi-Fi, HTTP and JSON | Data exchange between the ESP32 and backend |

The exact backend database, software versions, relay configuration and hardware wiring should be established from the implementation and prototype documentation.

### Environmental Monitoring Workflow

1. The DHT11 and LDR provide environmental measurements.
2. The ESP32 reads the sensor values.
3. The ESP32 sends the readings to the backend using an HTTP POST request.
4. The backend processes and stores the submitted readings.
5. The web application retrieves available data through the backend.

### Remote Device-Control Workflow

1. A user requests a device-state change through the web application.
2. The backend manages the desired device state.
3. The ESP32 periodically requests the desired states from the backend.
4. The ESP32 applies the received states through its relay outputs.
5. The ESP32 reports the applied states to the backend.

## 4. Hardware Components

The current prototype includes the following identified components:

| Component | Purpose |
|---|---|
| ESP32 development board | Main embedded controller |
| DHT11 sensor module | Temperature and humidity measurement |
| LDR sensor module | Ambient light detection |
| Relay module(s) | Switching connected electrical devices |
| Bulb holder | Physical mounting and connection of the lighting load |
| LED bulb | Controlled lighting device |
| DC cooling fan | Controlled ventilation device |

Component specifications, electrical ratings, GPIO connections, power requirements and wiring details should be documented in the hardware documentation.

### Hardware Photographs

The component photographs are maintained in the repository's documentation image directory.

| Component | Image location |
|---|---|
| ESP32 development board | `docs/images/components/esp32-board.jpg` |
| DHT11 sensor | `docs/images/components/dht11.jpg` |
| LDR sensor module | `docs/images/components/ldr-module.jpg` |
| Relay module | `docs/images/components/relay-module.jpg` |
| Bulb holder | `docs/images/components/bulb-holder.jpg` |
| LED bulb | `docs/images/components/led-bulb.jpg` |
| DC cooling fan | `docs/images/components/dc-fan.jpg` |

Replace these filenames with the actual image filenames you add to the repository, or rename your photographs to match them.

### Physical Prototype

**[Image placeholder: HomePilot physical prototype]**

Add a photograph of the complete assembled HomePilot setup here.

Suggested location: `docs/images/prototype/homepilot-prototype.jpg`

### Hardware Connections

The ESP32 pin assignments identified in the current firmware are:

| Component | ESP32 GPIO | Configuration |
|---|---:|---|
| DHT11 | GPIO 4 | Digital data |
| LDR module | GPIO 32 | Analogue input |
| Lighting relay | GPIO 5 | Digital output |
| Fan relay | GPIO 18 | Digital output |

These assignments describe the firmware configuration. Refer to the hardware wiring guide for the verified physical connections and power arrangement.

A complete circuit schematic will be added to the documentation when available.

## 5. Web Application

**[Image placeholder: HomePilot web dashboard]**

Add a screenshot of the HomePilot dashboard here.

Suggested location: `docs/images/dashboard/homepilot-dashboard.png`

The web application is responsible for presenting information obtained from the backend and providing the interface for remote device-control operations.

Further details about its implementation, components, routes and setup instructions are maintained in the frontend documentation.

## 6. Repository Structure

The repository is organised into three primary implementation areas:

```text
HomePilot/
│
├── backend/       # Django backend and API services
│
├── firmware/      # ESP32 embedded firmware
│
├── web/           # React web application
│
├── docs/          # Project and technical documentation
│
├── .gitignore
│
└── README.md      # Main project documentation
```

The documentation directory contains supporting material covering system architecture, hardware, firmware, backend services, frontend implementation, API interfaces and development setup.

## 7. Getting Started

HomePilot consists of interconnected components that need to be configured and run independently.

The following is an overview of the development setup. Detailed, implementation-specific instructions should be maintained in the relevant documentation.

### Prerequisites

The development environment requires:

- Python.
- Node.js and npm.
- Arduino IDE.
- ESP32 board support for Arduino IDE.
- An ESP32 development board.
- The required sensors and relay hardware.
- A Wi-Fi network accessible to the ESP32 and backend.
- Access to the HomePilot source repository.

### Backend Setup

The backend is located in the `backend/` directory.

Refer to `docs/backend/backend-guide.md` and `docs/setup/development-setup.md` for the verified installation, configuration and execution instructions.

### Frontend Setup

The frontend is located in the `web/` directory.

Refer to `docs/frontend/frontend-guide.md` for the verified installation, configuration and execution instructions.

### ESP32 Firmware Setup

The firmware is located in the `firmware/` directory.

The ESP32 firmware requires the appropriate board configuration, installed libraries, Wi-Fi credentials and a reachable backend API.

Refer to `docs/firmware/firmware-guide.md` for the complete instructions.

**Important:** Do not commit private Wi-Fi credentials, API secrets or other sensitive configuration values to the repository. Use local configuration files excluded through `.gitignore` and provide safe example configuration files where appropriate.

## 8. API Communication

The current ESP32 firmware defines the following backend endpoints:

| Method | Endpoint | Purpose |
|---|---|---|
| POST | `/api/sensors/readings/` | Submit environmental sensor readings |
| GET | `/api/device/desired/` | Retrieve desired device states |
| POST | `/api/device/report/` | Report applied device states |

The firmware uses JSON payloads for data exchange.

The complete API reference, including request and response structures, validation, authentication and implementation details, should be documented in `docs/api/api-reference.md` after inspection of the backend source code.

## 9. Project Documentation

The `docs/` directory provides more detailed technical information about HomePilot.

The documentation covers:

- System architecture and data flows.
- Hardware components and specifications.
- ESP32 pin configuration and hardware connections.
- Firmware structure and operation.
- Backend architecture and API implementation.
- Frontend architecture and dashboard functionality.
- API reference.
- Development environment and setup instructions.
- Project images, diagrams and supporting materials.

## 10. Development Status

HomePilot has been developed as a working physical IoT prototype, bringing together environmental sensing, backend communication, web-based monitoring and remote device control.

The repository is being organised to provide a complete and reproducible technical account of the system.

Further development and documentation may include:

- A complete circuit schematic.
- More detailed hardware and electrical specifications.
- Improved firmware configuration and error handling.
- Expanded system testing and performance evaluation.
- Additional security and reliability improvements.
- More comprehensive technical and developer documentation.

## 11. Research and Learning

HomePilot also serves as a practical study of end-to-end IoT development.

It provides a basis for examining the engineering considerations involved in integrating embedded devices, sensors, actuators, network communication, backend services, databases and web applications into a single functional system.

The project documentation is intended to make its design, implementation decisions, technical challenges and evaluation accessible to developers, researchers and other interested contributors.

## 12. Contributions

Contributions, suggestions and technical discussions are welcome.

Before proposing changes, contributors should review the relevant documentation and understand the responsibilities of the hardware, firmware, backend and frontend components.

## 13. License

The project's licensing terms will be specified here once the repository's license has been selected.

---

**HomePilot**

*An exploration of practical, end-to-end IoT system development.*