# Setup

This guide describes how to run the three parts of HomePilot together: the Django backend, the Next.js dashboard and the ESP32 firmware. It is a setup guide, not a record of a successful installation. The commands were **not executed** during this documentation pass.

## 1. What you are running

| Part | Directory | Runtime | Address used here |
|---|---|---|---|
| Backend API | `backend/` | Python, Django, SQLite | `http://127.0.0.1:8000` |
| Dashboard | `web/` | Node.js, Next.js | `http://localhost:3000` |
| Firmware | `firmware/HomePilot/` | PlatformIO, ESP32 | Three API URLs compiled into `src/main.cpp` |

The ESP32 and the browser are both clients of Django. They do not connect to each other.

## 2. Choose the backend port

This documentation uses **port 8000**, which matches `web/.env.example` and Django's default `runserver` port. The repository also contains **9000** in `web/lib/data/api.js` (fallback), `web/.env.local` (local, untracked) and the firmware source.

To use 8000 consistently:

1. start Django on port 8000;
2. set `NEXT_PUBLIC_API_BASE_URL=http://127.0.0.1:8000` in `web/.env.local`;
3. set the three firmware URLs in `src/main.cpp` to port 8000.

Changing these is a local configuration or source edit. The repository values were not modified during this documentation pass.

## 3. Prerequisites

| Requirement | Notes |
|---|---|
| Python 3.x and `pip` | The local environment recorded in `backend/venv/pyvenv.cfg` is Python 3.13.5; no official minimum is declared |
| Node.js and npm | Required by Next.js 16.4 and the dependencies in `web/package.json` |
| VS Code with the PlatformIO IDE extension, or PlatformIO Core | For the ESP32 firmware |
| ESP32 board, DHT11, LDR module, relay module and loads | Physical hardware; wiring and ratings are not verified |
| 2.4 GHz Wi-Fi network | The ESP32 uses station mode |
| A network path from the ESP32 to the backend host | The backend must listen on an interface reachable over the LAN |

Backend dependencies are pinned in `backend/requirements.txt`:

```text
Django==6.1.2
djangorestframework==3.18.3
django-cors-headers==4.9.0
```

## 4. Backend

### 4.1 Install and migrate

From the repository root:

```bash
cd backend
python -m venv venv
# activate the environment for your shell:
#   Windows PowerShell: .\venv\Scripts\Activate.ps1
#   macOS/Linux:        source venv/bin/activate
python -m pip install --upgrade pip
pip install -r requirements.txt
python manage.py migrate
```

`venv/` and `db.sqlite3` are ignored by `backend/.gitignore`. A fresh clone has no database; `migrate` creates one.

### 4.2 Run

```bash
python manage.py runserver 0.0.0.0:8000
```

`0.0.0.0` makes the server listen on all IPv4 interfaces so the ESP32 can reach it. `127.0.0.1` is reachable only from the same computer. The admin is at `http://127.0.0.1:8000/admin/`; the sensor and device models are not registered there because `backend/sensors/admin.py` is commented out.

### 4.3 Check

```bash
curl "http://127.0.0.1:8000/api/device/"
curl "http://127.0.0.1:8000/api/sensors/readings/?limit=5"
```

The first device request creates the single device row. An empty sensor response has `current: null` and `history: []` for each group.

## 5. Frontend

### 5.1 Install and configure

```bash
cd web
npm install
```

Create `.env.local` from the example and point it at the backend:

```powershell
Copy-Item .env.example .env.local
```

```dotenv
NEXT_PUBLIC_API_BASE_URL=http://127.0.0.1:8000
```

Use `npm ci` instead of `npm install` if you want the exact dependency graph from `package-lock.json`. `.env*` is ignored by `web/.gitignore`; `NEXT_PUBLIC_*` values are embedded in the browser bundle, so do not put secrets in them.

### 5.2 Run

```bash
npm run dev
```

Open `http://localhost:3000`. The root route redirects to `/sensors`.

The browser origin must be one of Django's allowed CORS origins: `http://localhost:3000` or `http://127.0.0.1:3000`. If you use a different host or port, update `CORS_ALLOWED_ORIGINS` in `backend/config/settings.py` (an application configuration change outside this documentation scope).

## 6. Firmware

The full firmware guide is in [Firmware](../firmware/README.md). The essential steps:

1. Open `firmware/HomePilot/` in VS Code with the PlatformIO extension, or use PlatformIO Core from that directory.
2. Set the Wi-Fi credentials and the three API URLs in `src/main.cpp`. Use the development computer's **LAN IP** and port 8000. Do not use `localhost`.
3. Build, upload and monitor:

```bash
pio run
pio run -t upload
pio device monitor
```

The serial monitor runs at `115200` baud. `include/secrets.h` exists but is **not** included by `main.cpp`; editing it alone does not change the build.

Compilation and upload were not verified during this documentation pass.

## 7. Network configuration

| Question | Answer |
|---|---|
| What address does the server listen on? | `0.0.0.0:8000` accepts connections on all IPv4 interfaces |
| What address does the ESP32 use? | The development computer's reachable LAN address, for example from `ipconfig` or `ip addr` |
| What address does the browser use? | `NEXT_PUBLIC_API_BASE_URL`, normally `http://127.0.0.1:8000` |
| What does CORS affect? | Browsers only; the ESP32 is not subject to CORS |

Additional points:

- The host firewall must allow inbound TCP on the backend port.
- Guest Wi-Fi isolation or VLAN rules can block the ESP32.
- A DHCP address change breaks the firmware's compiled URL; a DHCP reservation or stable hostname reduces that risk.
- The firmware uses HTTP, not HTTPS.

## 8. Startup order

1. Start Django on `0.0.0.0:8000`.
2. Confirm the API answers locally.
3. Start the dashboard and confirm it loads sensor data.
4. Configure and upload the firmware with the computer's LAN address.
5. Confirm the serial log shows Wi-Fi success and successful HTTP requests.
6. Confirm new sensor rows appear in the dashboard.
7. Open **Controls**, request a state change, and confirm the ESP32 reports back.

## 9. Verification checklist

- [ ] `python manage.py check` completes.
- [ ] `python manage.py showmigrations sensors` shows migrations `0001`–`0004` applied.
- [ ] `GET /api/device/` returns one device object.
- [ ] `GET /api/sensors/readings/` returns `temperature`, `humidity` and `light` groups.
- [ ] A POST to `/api/sensors/readings/` creates a row and returns `201`.
- [ ] A PATCH to `/api/device/` changes a desired state.
- [ ] `GET /api/device/desired/` returns only `light_state` and `fan_state`.
- [ ] A report POST updates `reported_*` and `last_reported_at`.
- [ ] The dashboard loads at `http://localhost:3000` and updates.
- [ ] `pio run` completes and the firmware uploads.
- [ ] The serial log shows successful sensor and device requests.
- [ ] The relay outputs match the reported booleans.
- [ ] The physical light and fan operate as expected.

The last item requires physical verification. Build, upload and runtime checks were not performed during this documentation pass.

## 10. Troubleshooting

| Symptom | Likely cause | Check |
|---|---|---|
| Dashboard shows a connection error | Backend not running, wrong port or wrong API URL | Open the API URL directly; confirm the port matches |
| Browser reports a CORS error | Frontend origin is not allowed | Use `localhost:3000` or `127.0.0.1:3000`, or update the backend setting |
| ESP32 cannot join Wi-Fi | Wrong credentials, 5 GHz-only network or weak signal | Check serial output; use 2.4 GHz |
| ESP32 joins Wi-Fi but HTTP fails | Backend on loopback, wrong LAN IP, firewall or port | Start on `0.0.0.0`; use the LAN IP; test from another device |
| No sensor values | Firmware not posting, wrong URL or empty database | Check the serial log and `GET /api/sensors/readings/` |
| Values stop updating | Device offline, DHT11 `NaN`, Wi-Fi loss or backend down | Check serial output; a DHT11 failure skips the whole sensor post |
| Light or fan does not switch | Relay polarity, wiring, supply or GPIO mismatch | Verify the module's active level and the physical wiring |
| Controls stay “waiting for the controller” | ESP32 not polling or report failed | Check desired/report HTTP status in the serial log |
| PATCH returns 400 | Empty body or non-boolean value | Send `light_state` and/or `fan_state` as booleans |
| Backend tests fail on `revision` | Tests are stale relative to migration `0004` | See the [status note](../README.md#status-and-next-steps) |
| `db.sqlite3` missing | It is ignored by Git | Run `python manage.py migrate` |
| Firmware ignores `secrets.h` | Not included by `main.cpp` | Edit the constants in `src/main.cpp` |
| Missing `DHT.h` / `ArduinoJson.h` | PlatformIO dependencies not resolved | Rebuild, or delete `.pio/` and rebuild |

## 11. Hosted deployment

The repository is configured for local development. A hosted backend would need a production server and reverse proxy, HTTPS and certificate handling, restricted host and origin settings, a production database, and a deployment-specific access-control design. None is configured. See [Architecture](../architecture/README.md#6-deployment-shape).

## 12. Related documentation

- [Architecture](../architecture/README.md)
- [Hardware](../hardware/README.md)
- [Firmware](../firmware/README.md)
- [Documentation index](../README.md)
- [Root README](../../README.md)
