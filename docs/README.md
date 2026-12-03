# HomePilot Documentation

HomePilot is an end-to-end IoT prototype that connects an ESP32 room controller to a Django API and a Next.js dashboard. These documents explain what the system does, why it is built the way it is, and how to run it.

The set is intentionally small. Each page has a distinct job; source-level walkthroughs are avoided unless they explain a system behaviour.

## Documents

| Document | Purpose |
|---|---|
| [Architecture](architecture/README.md) | The system as a whole, the monitoring and control workflows, and the local vs hosted deployment shape |
| [Hardware](hardware/README.md) | Components, their roles, GPIO connections and the limits of the wiring evidence |
| [Firmware](firmware/README.md) | What the ESP32 does, how it is configured, and how to build and upload it with PlatformIO |
| [Setup](setup/README.md) | Essential prerequisites and commands to run the backend, frontend and firmware together |

Also see the [root README](../README.md) for the project overview and [project images](images/).

## How to read the documentation

The repository is the authority. Statements are qualified as follows:

| Label | Meaning |
|---|---|
| **Implemented** | Present in the current source, schema or configuration |
| **Not verified** | Described from the source or assets but not confirmed at runtime or on hardware |

This documentation pass did **not** run the backend or frontend, compile or upload the firmware, apply migrations, install dependencies, or measure the hardware. The repository photographs and screenshots are used as evidence that a build and UI exist, not as proof of electrical correctness or runtime behaviour.

## Project images

| Folder | Contents |
|---|---|
| [`images/components/`](images/components/) | Individual component reference images |
| [`images/prototype/`](images/prototype/) | Photographs of the assembled build |
| [`images/dashboard/`](images/dashboard/) | Dashboard screenshots |
| [`images/diagrams/`](images/diagrams/) | Editable Mermaid sources for the architecture and workflow diagrams |

## Status and next steps

**Implemented in source:** sensor ingestion, grouped sensor history, desired/reported device state, relay polling, dashboard monitoring and control, SQLite persistence.

**Verification still outstanding:**

1. Build and upload the PlatformIO firmware; confirm library resolution and serial output.
2. Run the Django migrations and test suite; reconcile the stale revision tests and README.
3. Install and run the frontend against the backend.
4. Verify relay polarity, wiring and load operation physically.
5. Confirm the ESP32 can reach the backend on the chosen LAN address and port.
6. Reconcile the port values (`8000` intended; `9000` still present in the frontend fallback and firmware) and the unused `include/secrets.h`.

**Access model:** the API accepts anonymous requests over plain HTTP, appropriate to the trusted local network this prototype targets. Other limitations include no local queue or retry, open-loop relay state, no pinned PlatformIO platform version, and incomplete component READMEs. None of these is hidden; they are described on the relevant pages.

## Documentation conventions

- Commands and paths refer to the actual repository files.
- The firmware is documented as a **PlatformIO** project at `firmware/HomePilot/`, with entry point `src/main.cpp`.
- The intended backend development port is **8000**; where the repository still uses `9000`, the difference is recorded rather than silently changed.
- No Wi-Fi password, API secret or private network address is reproduced.
