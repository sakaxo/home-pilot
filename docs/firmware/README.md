# HomePilot ESP32 Firmware Documentation

## 1. Overview

The HomePilot firmware is the embedded software responsible for connecting the physical hardware to the wider IoT system.

Developed for the ESP32 using PlatformIO, the firmware handles environmental data acquisition, wireless communication with the Django backend and remote control of the connected electrical devices.

Its main responsibilities include:

- Reading temperature and humidity from the DHT11 sensor.
- Acquiring ambient-light readings from the LDR module.
- Transmitting environmental measurements to the Django REST API.
- Retrieving desired lighting and fan states from the backend.
- Controlling the relay outputs connected to the ESP32.
- Reporting the output states applied by the firmware.

Through these functions, the ESP32 acts as the embedded control layer of HomePilot, connecting the physical hardware with the backend and Next.js dashboard.

The firmware project is located at:

`firmware/HomePilot/`

Its main application entry point is:

`firmware/HomePilot/src/main.cpp`

The project uses PlatformIO with the Arduino framework.

## 2. Firmware Project Structure

The firmware is organised as a PlatformIO project.

```text
firmware/HomePilot/
├── platformio.ini       # Board, framework and library declarations
├── src/
│   └── main.cpp         # Main firmware implementation
├── include/             # Header files and configuration-related files
├── lib/                 # Project-specific libraries
├── test/                # Test directory
└── README.md            # Firmware project notes
```

The `platformio.ini` file defines the ESP32 development environment, including the board, framework, serial monitor settings and external libraries.

The `src/main.cpp` file contains the main application logic, including sensor acquisition, Wi-Fi connectivity, API communication and relay control.

The firmware is maintained as a dedicated project within the HomePilot repository, separate from the Django backend and Next.js application.

## 3. Development Environment and Dependencies

HomePilot uses PlatformIO for ESP32 firmware development.

PlatformIO provides a project-based environment for managing the board configuration, embedded framework, external libraries, compilation and firmware upload.

The current project configuration is:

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

### 3.1 Development dependencies

| Dependency                  | Purpose                                                                |
| --------------------------- | ---------------------------------------------------------------------- |
| Espressif32 platform        | Provides the ESP32 toolchain and board definitions.                    |
| Arduino framework           | Provides the embedded programming environment and hardware interfaces. |
| Adafruit DHT sensor library | Handles communication with the DHT11 temperature and humidity sensor.  |
| ArduinoJson                 | Supports JSON processing for communication with the Django API.        |
| Adafruit Unified Sensor     | Provides the sensor abstraction dependency used by the DHT library.    |

The project uses the Arduino framework through PlatformIO rather than requiring a separate Arduino IDE project.

PlatformIO resolves the declared external libraries and framework dependencies when preparing the firmware build environment.

## 4. Firmware Configuration

The firmware requires Wi-Fi credentials and backend API addresses to establish communication with HomePilot.

These settings are defined in `src/main.cpp`.

The main configuration includes:

```cpp
const char* ssid = "...";
const char* password = "...";

const char* sensorUrl = "http://COMPUTER_LAN_IP:8000/api/sensors/readings/";
const char* deviceUrl = "http://COMPUTER_LAN_IP:8000/api/device/desired/";
const char* reportUrl = "http://COMPUTER_LAN_IP:8000/api/device/report/";
```

The values above illustrate the configuration structure. Actual Wi-Fi credentials and the development computer's network address should be supplied locally rather than published in the repository.

The backend URLs point to the Django service and correspond to three main firmware operations:

| Configuration | Purpose                                               |
| ------------- | ----------------------------------------------------- |
| `sensorUrl`   | Submits environmental readings to the backend.        |
| `deviceUrl`   | Retrieves the desired lighting and fan states.        |
| `reportUrl`   | Sends the states applied by the ESP32 back to Django. |

During local development, the firmware must use the development computer's reachable LAN IP address rather than `localhost` or `127.0.0.1`.

The configured backend port must also match the port on which Django is running.

### 4.1 Configuration header files

The firmware directory contains `include/secrets.example.h` and a local `include/secrets.h`.

These files provide an example of separating connection settings from the main firmware implementation.

However, the current `src/main.cpp` implementation uses its own Wi-Fi and API URL constants rather than including these header files. Therefore, the active firmware configuration is defined in `src/main.cpp`.

This distinction is important when changing the local network or backend address.

## 5. Firmware Operation

The firmware operates through a continuous execution loop that coordinates sensor acquisition, network communication and device control.

During initialisation, the ESP32 configures the required GPIO pins, initialises the DHT11 sensor and establishes a Wi-Fi connection.

After initialisation, the main loop periodically performs two principal operations:

1. Environmental sensor acquisition and transmission.
2. Retrieval and application of requested device states.

The two operations use independent timing intervals of approximately two seconds.

### 5.1 Firmware execution flow

```mermaid
flowchart TD
    A["Start ESP32"] --> B["Initialise Serial at 115200"]
    B --> C["Configure GPIO 5 and 18 as outputs"]
    C --> D["Set relay outputs OFF"]
    D --> E["Initialise DHT11"]
    E --> F["Connect to Wi-Fi"]
    F --> G["Enter main loop"]
    G --> H{"Wi-Fi connected?"}
    H -- No --> I["Attempt Wi-Fi reconnection"]
    I --> H
    H -- Yes --> J{"Sensor interval elapsed?"}
    J -- Yes --> K["Read DHT11 and LDR"]
    K --> L{"DHT readings valid?"}
    L -- No --> M["Skip sensor submission"]
    L -- Yes --> N["POST sensor readings"]
    J -- No --> O{"Device interval elapsed?"}
    M --> O
    N --> O
    O -- Yes --> P["GET desired device states"]
    P --> Q{"Valid boolean states?"}
    Q -- Yes --> R["Apply relay GPIO outputs"]
    R --> S["POST reported device states"]
    Q -- No --> T["Leave outputs unchanged"]
    O -- No --> G
    S --> G
    T --> G
```

_Figure 1: HomePilot ESP32 firmware execution flow._

The continuous loop allows the ESP32 to perform monitoring and control operations while maintaining its connection to the backend.

## 6. Environmental Sensor Acquisition

The ESP32 communicates with two environmental sensing components: the DHT11 and the LDR module.

### 6.1 Temperature and humidity acquisition

The DHT11 sensor provides temperature and relative-humidity measurements.

The firmware reads these values through the DHT sensor library and prepares them for transmission to the backend.

The DHT11 data connection uses GPIO 4.

If the firmware receives invalid temperature or humidity values, represented by `NaN`, it skips the sensor submission for that cycle.

This prevents an unsuccessful DHT11 reading from being submitted as a valid sensor record.

### 6.2 Ambient-light acquisition

The LDR module provides the ambient-light measurement.

The ESP32 obtains the reading using `analogRead()` on GPIO 32.

The resulting value is a raw analogue reading. The current implementation does not convert it into a calibrated illuminance measurement expressed in lux.

### 6.3 Sensor transmission

After obtaining valid sensor readings, the firmware packages the environmental values into a JSON payload and submits them to the Django backend.

The request uses:

`POST /api/sensors/readings/`

The backend receives the information and stores it in the sensor-reading database.

This creates the connection between physical environmental measurements and the monitoring information presented on the Next.js dashboard.

## 7. Backend Communication

The ESP32 communicates with Django through HTTP requests and JSON payloads.

Three API operations support the main embedded workflows.

| HTTP method | Endpoint                 | Firmware responsibility                                  |
| ----------- | ------------------------ | -------------------------------------------------------- |
| POST        | `/api/sensors/readings/` | Submit temperature, humidity and ambient-light readings. |
| GET         | `/api/device/desired/`   | Retrieve requested lighting and fan states.              |
| POST        | `/api/device/report/`    | Report the device states applied by the firmware.        |

### 7.1 Sensor data submission

The firmware sends environmental measurements to Django through an HTTP POST request.

The backend processes the incoming values and stores them as sensor records.

### 7.2 Desired-state retrieval

The ESP32 periodically sends an HTTP GET request to the desired-state endpoint.

The backend returns the current requested states for the lighting and fan.

The firmware interprets the returned JSON data and applies the corresponding relay outputs when valid boolean states are received.

### 7.3 Device-state reporting

After applying the retrieved states, the ESP32 submits an HTTP POST request to the reporting endpoint.

This allows the backend to maintain the latest reported values separately from the states requested through the dashboard.

The reported values represent the GPIO states written by the firmware rather than independent physical measurements of the connected devices.

## 8. Relay Control

The ESP32 controls two relay outputs.

| Device   |    GPIO | Firmware definition |
| -------- | ------: | ------------------- |
| Lighting |  GPIO 5 | `lightBulbRelayPin` |
| Fan      | GPIO 18 | `fanRelayPin`       |

The firmware defines the relay states as:

```cpp
const int RELAY_ON = HIGH;
const int RELAY_OFF = LOW;
```

During initialisation, both relay GPIO pins are configured as outputs and set to their OFF values.

When a valid desired-state response is received, the firmware writes the corresponding values to the two GPIO pins.

The lighting and fan can therefore be controlled independently through the backend.

After applying the requested values, the firmware reports the resulting GPIO states to Django.

The current implementation writes both relay outputs and submits a report after each successful desired-state retrieval, even when the requested values have not changed.

## 9. Timing and Communication Behaviour

The firmware uses periodic execution intervals to coordinate sensor acquisition and device control.

| Operation                           | Interval or configuration |
| ----------------------------------- | ------------------------- |
| Sensor acquisition and submission   | 2,000 milliseconds        |
| Desired-state polling               | 2,000 milliseconds        |
| Initial Wi-Fi connection timeout    | 20 seconds                |
| HTTP connection and request timeout | 5 seconds                 |
| Serial communication                | 115200 baud               |

These intervals allow the firmware to perform monitoring and control operations repeatedly without requiring a continuous network connection to the backend.

The main loop uses sequential, synchronous HTTP operations. Consequently, network requests can temporarily delay subsequent sensor or control operations while the ESP32 waits for a response.

If network connectivity is interrupted, the firmware attempts to reconnect to Wi-Fi. Sensor readings generated while the device is offline are not retained in a local queue for later transmission.

At startup, the relay outputs are initialised to their OFF values until the firmware successfully retrieves and applies the desired states.

These behaviours are relevant when evaluating the responsiveness and communication characteristics of the prototype.

## 10. GPIO Configuration Summary

The following table summarises the firmware's hardware interface.

| Function        | ESP32 GPIO | Direction      |
| --------------- | ---------: | -------------- |
| DHT11 data      |     GPIO 4 | Digital input  |
| LDR measurement |    GPIO 32 | Analogue input |
| Lighting relay  |     GPIO 5 | Digital output |
| Fan relay       |    GPIO 18 | Digital output |

The GPIO assignments provide the electrical interface between the ESP32 firmware and the HomePilot hardware components.

For the complete hardware description and component arrangement, see the [Hardware Documentation](../hardware/README.md).

## 11. Building, Uploading and Monitoring

PlatformIO provides the commands required to build the firmware, upload it to the ESP32 and inspect serial output.

Open a terminal inside:

`firmware/HomePilot/`

### 11.1 Build the firmware

```bash
pio run
```

This command prepares and compiles the firmware using the configuration in `platformio.ini`.

### 11.2 Upload to the ESP32

```bash
pio run -t upload
```

To specify a particular serial port:

```bash
pio run -t upload --upload-port COM4
```

Replace `COM4` with the appropriate port for the connected board.

### 11.3 Open the serial monitor

```bash
pio device monitor
```

To specify the port and baud rate:

```bash
pio device monitor --port COM4 --baud 115200
```

The serial monitor is useful for observing Wi-Fi connection messages, sensor readings, HTTP communication and device-control operations.

### 11.4 Using Visual Studio Code

The same workflow is available through the PlatformIO IDE extension in Visual Studio Code.

Open `firmware/HomePilot/` as the PlatformIO project and use the available Build, Upload and Serial Monitor commands.

PlatformIO automatically manages the development platform, framework and external dependencies. Its local build and dependency cache is maintained in the `.pio/` directory.

## 12. Troubleshooting

| Symptom                                 | Possible cause                                                | Suggested action                                                           |
| --------------------------------------- | ------------------------------------------------------------- | -------------------------------------------------------------------------- |
| `pio` command not found                 | PlatformIO Core is not installed or available in the terminal | Install the PlatformIO IDE extension or PlatformIO Core.                   |
| Missing `DHT.h` or `ArduinoJson.h`      | Firmware dependencies have not been resolved                  | Rebuild the project and allow PlatformIO to resolve dependencies.          |
| Upload cannot open the serial port      | Incorrect port, USB cable or driver issue                     | Check the available serial ports and use a USB data cable.                 |
| Upload times out                        | ESP32 is not entering bootloader mode                         | Hold the BOOT button while initiating the upload if required by the board. |
| No serial output                        | Incorrect baud rate or serial port                            | Use the correct port and `115200` baud.                                    |
| ESP32 cannot connect to Wi-Fi           | Incorrect credentials, weak signal or incompatible network    | Review the Wi-Fi configuration and use a compatible 2.4 GHz network.       |
| HTTP requests fail after Wi-Fi connects | Incorrect backend address, port or firewall configuration     | Confirm Django is accessible through the computer's LAN address.           |
| Changes to `secrets.h` have no effect   | The active firmware does not include that header              | Update the active configuration in `src/main.cpp`.                         |
| Relay operates in reverse               | Relay module uses active-LOW logic                            | Check the module's input polarity and adjust the relay logic accordingly.  |
| Sensor readings are unavailable         | Sensor connection or reading problem                          | Inspect the sensor connections and serial output.                          |

## 13. Firmware Scope and Future Improvements

The current firmware provides the essential embedded functionality required by HomePilot: environmental monitoring, backend communication and remote relay control.

The implementation also presents opportunities for further development.

Potential improvements include:

- Moving Wi-Fi and API configuration into an actively included configuration header.
- Centralising the backend base URL to simplify network configuration.
- Introducing local buffering and retry mechanisms for sensor readings during network interruptions.
- Reducing delays caused by synchronous network operations.
- Adding physical feedback to confirm relay and connected-device operation.
- Improving communication resilience and reconnection handling.
- Introducing more flexible timing configuration for monitoring and control operations.

These improvements could enhance the reliability, maintainability and responsiveness of the embedded system.

## 14. Related Documentation

- [System Architecture](../architecture/README.md)
- [Hardware Documentation](../hardware/README.md)
- [Setup Guide](../setup/README.md)
- [Documentation Index](../README.md)
