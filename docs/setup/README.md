# HomePilot Setup Guide

This guide explains how to configure and run the three main components of HomePilot: the Django backend, the Next.js web application and the ESP32 firmware.

The setup process brings these components together so that environmental readings can be collected, stored and displayed through the dashboard, while users can remotely control the connected lighting and fan.

## 1. System Requirements

HomePilot consists of three independently developed components that communicate through the backend.

| Component | Project directory     | Technology                                    | Local address or interface          |
| --------- | --------------------- | --------------------------------------------- | ----------------------------------- |
| Backend   | `backend/`            | Python, Django, Django REST Framework, SQLite | `http://127.0.0.1:8000`             |
| Frontend  | `web/`                | Node.js, Next.js, React                       | `http://localhost:3000`             |
| Firmware  | `firmware/HomePilot/` | PlatformIO, ESP32, Arduino framework          | HTTP communication with the backend |

The ESP32 and the Next.js dashboard are separate clients of the Django backend. The backend acts as the central communication point between the embedded hardware and the web application.

### Prerequisites

| Requirement                                               | Purpose                                       |
| --------------------------------------------------------- | --------------------------------------------- |
| Python 3.x and pip                                        | Backend development and execution             |
| Node.js and npm                                           | Next.js application development               |
| VS Code with PlatformIO IDE extension, or PlatformIO Core | ESP32 firmware development                    |
| ESP32 development board                                   | Embedded processing and network communication |
| DHT11 sensor                                              | Temperature and humidity monitoring           |
| LDR module                                                | Ambient-light monitoring                      |
| Relay module                                              | Switching the connected electrical devices    |
| LED bulb and DC fan                                       | Physical output devices                       |
| 2.4 GHz Wi-Fi network                                     | ESP32 wireless connectivity                   |

The backend dependencies are defined in `backend/requirements.txt`:

```text
Django==6.1.2
djangorestframework==3.18.3
django-cors-headers==4.9.0
```

The frontend dependencies are managed through `web/package.json` and `web/package-lock.json`.

The firmware dependencies and board configuration are managed through the existing PlatformIO project.

## 2. Backend Setup

The backend is responsible for receiving sensor readings, storing environmental data, managing device states and providing API endpoints for the ESP32 and Next.js application.

### 2.1 Create the Python environment

From the repository root, navigate to the backend directory:

```bash
cd backend
```

Create a virtual environment:

```bash
python -m venv venv
```

Activate the environment.

**Windows PowerShell:**

```powershell
.\venv\Scripts\Activate.ps1
```

**macOS/Linux:**

```bash
source venv/bin/activate
```

Upgrade pip and install the project dependencies:

```bash
python -m pip install --upgrade pip
pip install -r requirements.txt
```

### 2.2 Prepare the database

HomePilot uses SQLite for data persistence.

Run the Django migrations:

```bash
python manage.py migrate
```

This prepares the database and creates the tables required by the application.

The database stores:

- Environmental sensor readings.
- Temperature, humidity and light measurement history.
- The room-device record.
- Desired lighting and fan states.
- Reported device states and their reporting timestamp.

SQLite is used because it provides a lightweight database suitable for the current prototype without requiring a separate database server.

### 2.3 Start the backend

Run the Django development server:

```bash
python manage.py runserver 0.0.0.0:8000
```

The backend is now available on port `8000`.

The `0.0.0.0` binding allows other devices on the local network, including the ESP32, to reach the backend through the development computer's network address.

For local access from the development computer, use:

`http://127.0.0.1:8000`


### 2.4 Check the backend API

The following endpoints can be used to inspect the backend responses.

**Retrieve device information:**

```bash
curl http://127.0.0.1:8000/api/device/
```

**Retrieve recent sensor readings:**

```bash
curl "http://127.0.0.1:8000/api/sensors/readings/?limit=5"
```

These endpoints provide access to the device-state information and environmental monitoring data used by the dashboard.

## 3. Frontend Setup

The HomePilot dashboard is developed using Next.js and React. It provides the interface for viewing environmental conditions, reviewing sensor history and controlling the connected devices.

### 3.1 Install dependencies

Open a new terminal from the repository root and navigate to the frontend directory:

```bash
cd web
```

Install the required dependencies:

```bash
npm install
```

Alternatively, use the lockfile to install the exact dependency graph:

```bash
npm ci
```

### 3.2 Configure the backend URL

Create a local environment configuration file using the supplied example.

**Windows PowerShell:**

```powershell
Copy-Item .env.example .env.local
```

Set the backend address in `web/.env.local`:

```dotenv
NEXT_PUBLIC_API_BASE_URL=http://127.0.0.1:8000
```

This tells the Next.js application where to send API requests.

The configured address must correspond to the Django backend environment being used.

The `NEXT_PUBLIC_` prefix makes this value available to the browser application. It should contain the API base URL, not private credentials or secrets.

### 3.3 Start the frontend

Run the Next.js development server:

```bash
npm run dev
```

Open the dashboard in a browser:

`http://localhost:3000`

The root route redirects to the sensor dashboard at `/sensors`.

The browser communicates with the Django API to retrieve monitoring information and submit device-control requests.

### 3.4 Frontend and backend communication

The frontend and backend must use compatible addresses and ports.

The Django CORS configuration currently permits these local frontend origins:

- `http://localhost:3000`
- `http://127.0.0.1:3000`

If the frontend is accessed through a different host or port, the corresponding origin must be configured in Django's `CORS_ALLOWED_ORIGINS` setting.

CORS applies to browser-based requests. It does not control the ESP32's HTTP communication with the backend.

## 4. ESP32 Firmware Setup

The ESP32 firmware provides the connection between the physical hardware and the Django backend.

It reads environmental information from the connected sensors, transmits measurements, retrieves requested device states and controls the relay outputs.

HomePilot uses PlatformIO as its firmware development environment.

### 4.1 Open the firmware project

The firmware project is located at:

`firmware/HomePilot/`

Open this directory in Visual Studio Code with the PlatformIO IDE extension installed.

Alternatively, use PlatformIO Core from a terminal opened inside the firmware project directory.

PlatformIO manages the board configuration, framework and required libraries using the project's `platformio.ini` file.

### 4.2 Configure Wi-Fi and backend communication

The firmware requires the credentials of the Wi-Fi network and the backend address.

Open:

`firmware/HomePilot/src/main.cpp`

Configure the Wi-Fi credentials and API URLs to match the development environment.

The backend URLs must point to the computer hosting Django, using its reachable LAN IP address and the configured backend port.

For example:

```text
http://192.168.1.100:8000
```

The address above is illustrative. Replace it with the actual LAN address of the development computer.

Do not use `localhost` or `127.0.0.1` in the ESP32 firmware. Those addresses refer to the ESP32 itself, not the computer hosting Django.

The firmware uses these API endpoints:

| Operation                      | Endpoint                      |
| ------------------------------ | ----------------------------- |
| Submit sensor readings         | `POST /api/sensors/readings/` |
| Retrieve desired device states | `GET /api/device/desired/`    |
| Report applied device states   | `POST /api/device/report/`    |

The firmware configuration must use the same backend host and port as the running Django service.

### 4.3 Build and upload the firmware

From the firmware project directory, run:

**Build:**

```bash
pio run
```

**Upload to the ESP32:**

```bash
pio run -t upload
```

**Open the serial monitor:**

```bash
pio device monitor
```

The serial monitor uses a baud rate of `115200`.

The serial output provides useful information about Wi-Fi connectivity, sensor readings, HTTP communication and device-control operations.

## 5. Network Configuration

Network communication is an important part of HomePilot because the ESP32 must communicate with the Django backend running on another device.

### 5.1 Understanding the network arrangement

During local development, the computer hosting Django and the ESP32 should be connected to a network that allows communication between them.

The arrangement is:

```text
                 Local Wi-Fi Network
                         |
              +----------+----------+
              |                     |
            ESP32              Development PC
                                   |
                              Django API
                                   |
                                SQLite
                                   |
                             Next.js App
                                   |
                                Browser
```

The ESP32 communicates with the backend through Wi-Fi, while the browser communicates with the same backend through HTTP requests.

### 5.2 Understanding the different addresses

| Address                            | Purpose                                                           |
| ---------------------------------- | ----------------------------------------------------------------- |
| `0.0.0.0:8000`                     | Interface on which Django listens for incoming connections.       |
| `127.0.0.1:8000`                   | Local address for accessing Django from the development computer. |
| Computer's LAN IP with port `8000` | Address used by the ESP32 to reach Django.                        |
| `localhost:3000`                   | Local address used to access the Next.js dashboard.               |

The distinction between these addresses is important.

`0.0.0.0` tells Django to listen on all available IPv4 interfaces. It is not the address that should be entered into the ESP32 firmware.

The ESP32 must use the development computer's actual LAN address.

### 5.3 Find the computer's LAN IP address

**Windows:**

```powershell
ipconfig
```

Locate the IPv4 address under the active Wi-Fi adapter.

**macOS/Linux:**

```bash
ip addr
```

Use the address assigned to the active network interface.

Update the firmware's backend URLs with this address.

### 5.4 Additional network considerations

- Ensure the development computer's firewall permits incoming TCP connections on port `8000`.
- Ensure the ESP32 and development computer can communicate over the same network or through an available network route.
- Some guest Wi-Fi networks use client isolation, which prevents connected devices from communicating with each other.
- If the computer's LAN IP address changes, update the firmware configuration accordingly.
- A DHCP reservation or stable local hostname can help maintain a consistent backend address.

The current firmware uses HTTP for communication with the backend.

## 6. Running the Complete System

Once the backend, frontend and firmware have been configured, the following startup sequence brings HomePilot together.

### Step 1: Start the backend

From the backend directory, activate the Python environment and run:

```bash
python manage.py runserver 0.0.0.0:8000
```

### Step 2: Confirm backend availability

Open the backend API in a browser:

`http://127.0.0.1:8000/api/device/`

Confirm that the Django service responds.

### Step 3: Start the frontend

From the frontend directory, run:

```bash
npm run dev
```

Open:

`http://localhost:3000`

Navigate to the dashboard and confirm that the application loads.

### Step 4: Connect the ESP32

Ensure the firmware has the correct Wi-Fi credentials and backend LAN address.

Build and upload the firmware using PlatformIO.

### Step 5: Monitor device communication

Open the PlatformIO serial monitor:

```bash
pio device monitor
```

Observe the connection messages, sensor readings and HTTP responses.

### Step 6: Observe environmental monitoring

As the ESP32 collects and submits sensor readings, the Django backend stores the information and makes it available to the dashboard.

The sensor dashboard displays the available environmental readings and recent history.

### Step 7: Test remote device control

Open the Controls section of the dashboard.

Request an ON or OFF state for the lighting or fan and observe the reported device state.

The ESP32 retrieves the requested state from Django, applies the corresponding relay GPIO output and reports the applied values to the backend.

## 7. System Operation and Verification

The following checks provide a practical way to evaluate the main HomePilot workflows.

| Area                   | What to examine                                                            |
| ---------------------- | -------------------------------------------------------------------------- |
| Backend                | Django starts successfully and responds to API requests.                   |
| Database               | Sensor readings and device-state information are stored.                   |
| Frontend               | The Next.js dashboard loads and retrieves information from Django.         |
| Sensor communication   | The ESP32 submits temperature, humidity and light readings.                |
| Sensor history         | New readings appear in the dashboard and are available through the API.    |
| Device control         | Dashboard requests update the desired device states.                       |
| Firmware communication | The ESP32 retrieves desired states and submits device reports.             |
| Relay outputs          | The GPIO outputs respond to the requested states.                          |
| Physical operation     | The connected lighting and fan respond to the relay switching arrangement. |

These checks cover both software communication and the interaction between the embedded controller and physical devices.

The reported relay state should be interpreted as the GPIO value applied by the firmware. Independent confirmation of the actual physical operation would require suitable feedback hardware.

## 8. Troubleshooting

| Symptom                                         | Possible cause                                                           | Suggested action                                                       |
| ----------------------------------------------- | ------------------------------------------------------------------------ | ---------------------------------------------------------------------- |
| Dashboard cannot retrieve data                  | Backend is unavailable or the API URL is incorrect                       | Confirm Django is running and check `NEXT_PUBLIC_API_BASE_URL`.        |
| Browser reports a CORS error                    | Frontend origin is not allowed by Django                                 | Check `CORS_ALLOWED_ORIGINS`.                                          |
| ESP32 cannot connect to Wi-Fi                   | Incorrect credentials, weak signal or incompatible network               | Check the credentials and use a 2.4 GHz network.                       |
| ESP32 connects to Wi-Fi but cannot reach Django | Incorrect LAN IP, firewall restriction or inaccessible backend interface | Check the backend address and ensure Django listens on `0.0.0.0:8000`. |
| Dashboard shows no sensor readings              | ESP32 is not submitting readings or the database has no entries          | Check the serial monitor and sensor-reading API.                       |
| Sensor readings stop updating                   | Network interruption or unsuccessful sensor reading                      | Check firmware serial output and sensor connections.                   |
| Light or fan does not switch                    | Relay configuration, wiring or output connection issue                   | Check the relay module, GPIO assignments and electrical connections.   |
| Dashboard shows no reported device state        | ESP32 has not submitted a device report                                  | Check desired-state polling and report requests in the serial monitor. |
| API returns a 400 response                      | Request body is missing or contains invalid values                       | Check the endpoint payload and ensure state values are booleans.       |
| PlatformIO cannot resolve a library             | Dependency resolution or project configuration issue                     | Review `platformio.ini` and rebuild the firmware project.              |
| Database is unavailable                         | Database has not been created                                            | Run `python manage.py migrate` from the backend directory.             |

## 9. Hosted Deployment Considerations

The current setup guide focuses on local development, where Django runs on a development computer and the ESP32 communicates with it over a local network.

A hosted deployment would allow the backend to run on a remotely accessible server. In that arrangement, the ESP32 and Next.js application would use the hosted backend address rather than the development computer's LAN address.

Such an environment would require an appropriate production application server, reverse proxy, HTTPS configuration, production database and deployment-specific network settings.

The local development commands in this guide should not be treated as production deployment instructions.

## 10. Related Documentation

- [System Architecture](../architecture/README.md)
- [Hardware Documentation](../hardware/README.md)
- [Firmware Documentation](../firmware/README.md)
- [Documentation Index](../README.md)
- [Main Project README](../../README.md)
