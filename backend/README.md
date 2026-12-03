# HomePilot Backend

The HomePilot backend is a Django REST API built with Django REST Framework. It provides the central communication layer between the ESP32 hardware controller and the Next.js web dashboard.

The backend receives environmental sensor readings, stores monitoring data, manages the requested and reported states of the room's connected devices, and provides API endpoints for both the embedded firmware and the web application.

The backend uses SQLite for data persistence.

## 1. Device Control API

HomePilot currently controls one room device with two outputs: a light and a fan. The backend maintains a single `Device` record, which is created automatically when required. Consequently, the device-control endpoints do not require a device ID in their URLs.

### Dashboard Endpoints

The following endpoints are used by the Next.js dashboard.

| Method  | Endpoint       | Purpose                                                   |
| ------- | -------------- | --------------------------------------------------------- |
| `GET`   | `/api/device/` | Retrieves the current desired and reported device states. |
| `PATCH` | `/api/device/` | Updates the requested state of the light, fan or both.    |

**GET `/api/device/`**

Returns the current device information, including:

- `light_state`: The desired state of the light.
- `fan_state`: The desired state of the fan.
- `reported_light_state`: The last light state reported by the ESP32.
- `reported_fan_state`: The last fan state reported by the ESP32.
- `last_reported_at`: The timestamp of the most recent device report.

A `null` reported state means the firmware has not reported that state yet. It must not be interpreted as OFF.

**PATCH `/api/device/`**

Accepts one or both requested state fields:

```json
{
  "light_state": true,
  "fan_state": false
}
```

The request updates the desired state stored by the backend. It does not directly change the reported state or communicate with the ESP32 at the moment the dashboard request is received.

### Firmware Endpoints

The ESP32 uses two endpoints to retrieve requested device states and report the output values it has applied.

| Method | Endpoint               | Purpose                                            |
| ------ | ---------------------- | -------------------------------------------------- |
| `GET`  | `/api/device/desired/` | Retrieves the latest desired light and fan states. |
| `POST` | `/api/device/report/`  | Submits the states applied by the ESP32 firmware.  |

**GET `/api/device/desired/`**

Returns the latest requested device states:

```json
{
  "light_state": true,
  "fan_state": false
}
```

The firmware periodically polls this endpoint and uses the returned values to determine the GPIO output values for the light and fan relay channels.

**POST `/api/device/report/`**

After applying the requested states, the ESP32 sends a report to the backend.

Example request:

```json
{
  "reported_light_state": true,
  "reported_fan_state": false
}
```

At least one reported state is required. The backend stores the submitted reported values separately from the desired states.

The reported values represent the GPIO states applied by the firmware. They are not independent measurements of the relay contacts or confirmation that the connected light and fan physically operated.

## 2. Device-Control Workflow

The device-control process involves the dashboard, Django backend, database and ESP32 firmware.

1. The user selects ON or OFF for the light or fan through the dashboard.
2. The dashboard sends a PATCH request to `/api/device/`.
3. Django stores the requested state in the device record.
4. The ESP32 periodically polls `/api/device/desired/` to retrieve the latest requested states.
5. The firmware writes the corresponding values to the relay-control GPIO pins.
6. The ESP32 submits the applied states through `/api/device/report/`.
7. Django stores the reported values.
8. The dashboard periodically retrieves `/api/device/` and displays the desired and reported states.

This approach separates the user's request from the embedded controller's subsequent application of that request.

A successful dashboard request confirms that the backend accepted the requested state. It does not, by itself, mean that the ESP32 has applied the change.

The dashboard can use the difference between desired and reported values to indicate whether the requested state has been reflected in the latest firmware report. A `null` reported value indicates that no report has been received yet.

## 3. Sensor Monitoring API

The backend also provides an endpoint for receiving environmental measurements from the ESP32.

| Method | Endpoint                 | Purpose                                                                     |
| ------ | ------------------------ | --------------------------------------------------------------------------- |
| `POST` | `/api/sensors/readings/` | Receives and stores environmental sensor readings.                          |
| `GET`  | `/api/sensors/readings/` | Retrieves current measurements and recent sensor history for the dashboard. |

### POST `/api/sensors/readings/`

The ESP32 submits readings collected from the DHT11 temperature and humidity sensor and the LDR ambient-light module.

The data is sent as JSON through an HTTP POST request.

The backend processes the submitted values and stores accepted readings as sensor records. Each successful submission creates a new record, preserving the history of measurements.

### GET `/api/sensors/readings/`

The dashboard uses this endpoint to retrieve environmental monitoring information.

The request supports the `limit` query parameter to control the amount of recent history returned.

For example:

```text
GET /api/sensors/readings/?limit=30
```

The response groups the measurements into temperature, humidity and light data. Each group provides the current available value, timestamp and recent historical readings.

Where a measurement is unavailable, the API returns `null` rather than an artificial reading.

## 4. Backend Data Management

The backend uses Django's ORM to manage database operations.

SQLite stores the project's sensor history and room-device information.

The main data responsibilities are:

- **Sensor readings:** Store environmental measurements submitted by the ESP32.
- **Device state:** Maintain the desired light and fan states.
- **Reported state:** Store the latest values submitted by the ESP32 after applying the requested outputs.

Sensor readings are stored as historical records, while the device state is maintained in a single room-device record.

This arrangement supports the monitoring and control requirements of the current HomePilot prototype.

## 5. API Communication and Integration

The Django REST API provides a common interface for the embedded and application layers.

The ESP32 communicates with the backend over Wi-Fi using HTTP requests and JSON payloads. The Next.js dashboard also communicates with the backend using HTTP requests.

The backend therefore serves two distinct clients:

| Client            | Communication responsibilities                                                           |
| ----------------- | ---------------------------------------------------------------------------------------- |
| ESP32 firmware    | Submit sensor readings, retrieve desired device states and report applied output states. |
| Next.js dashboard | Retrieve sensor information and device states, and submit device-control requests.       |

The browser does not communicate directly with the ESP32. Likewise, the ESP32 does not communicate directly with the SQLite database. All application-level data exchange takes place through the Django API.

For local development, the backend is intended to run on port `8000`. The ESP32 must use the computer's reachable LAN address, while the frontend uses its configured API base URL.

See the [HomePilot Setup Guide](../docs/setup/README.md) and [System Architecture](../docs/architecture/README.md) for the complete integration and network configuration details.

## 6. Development Configuration

The backend is developed with Python, Django and Django REST Framework.

The main development requirements include:

- Python
- Django
- Django REST Framework
- Django CORS Headers
- SQLite

The local development server can be started from the backend directory:

```bash
python manage.py runserver 0.0.0.0:8000
```

Binding to `0.0.0.0` allows other devices on the local network, including the ESP32, to reach the development server through the computer's LAN address, subject to firewall and network configuration.

The frontend's configured API base URL and the backend address used in the ESP32 firmware must point to the same backend environment.

## 7. API Access and Development Scope

The current HomePilot prototype uses anonymous API requests within its local development arrangement. Authentication is not part of the current implementation scope.

The backend is designed around the monitoring and device-control requirements of this single-room prototype. It does not currently include a command-history or audit-log mechanism for tracking every requested state change.

For a future deployment beyond the local prototype environment, the communication and deployment architecture can be extended with appropriate transport encryption, access controls, request protection and production infrastructure.

## 8. Running Backend Tests

Backend tests can be executed from the backend directory using Django's test command:

```bash
python manage.py test
```

The tests exercise backend functionality, including API operations for sensor data and device-state management.

Device API tests can simulate the communication sequence in which a client retrieves desired states and submits reported states. Such tests evaluate the backend's request handling and data-management behaviour; they do not independently establish that physical hardware executed a relay operation.

## 9. Related Documentation

- [System Architecture](../docs/architecture/README.md)
- [Hardware Documentation](../docs/hardware/README.md)
- [Firmware Documentation](../docs/firmware/README.md)
- [Setup Guide](../docs/setup/README.md)
