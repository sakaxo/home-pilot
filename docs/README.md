# HomePilot Documentation

HomePilot is an end-to-end Internet of Things (IoT) project that I designed and developed to demonstrate the integration of physical hardware, embedded systems, backend services, database management and a web application.

The documentation presents the engineering work behind HomePilot, explains how its different components interact, describes the design and implementation decisions, and provides the information needed to understand and set up the project.

## Documentation

| Document                                      | Description                                                                                                                                        |
| --------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| [System Architecture](architecture/README.md) | Explains the overall architecture, system components, environmental monitoring workflow, remote device-control workflow and network communication. |
| [Hardware](hardware/README.md)                | Documents the physical components, their functions, GPIO assignments and hardware integration.                                                     |
| [Firmware](firmware/README.md)                | Explains the ESP32 firmware, its responsibilities, sensor communication, device control and PlatformIO development environment.                    |
| [Setup Guide](setup/README.md)                | Provides the prerequisites and instructions for configuring and running the backend, frontend and firmware.                                        |

See the [main project README](../README.md) for an introduction to HomePilot, its objectives, capabilities and key features.

## Project Images and Diagrams

The `images/` directory contains visual materials that support the technical documentation and provide a visual representation of the project.

| Directory                                  | Contents                                                                   |
| ------------------------------------------ | -------------------------------------------------------------------------- |
| [`images/components/`](images/components/) | Photographs and reference images of the individual hardware components.    |
| [`images/prototype/`](images/prototype/)   | Photographs of the assembled HomePilot hardware prototype.                 |
| [`images/dashboard/`](images/dashboard/)   | Screenshots of the HomePilot web dashboard.                                |
| [`images/diagrams/`](images/diagrams/)     | System architecture diagrams and monitoring and control workflow diagrams. |

## Project Structure

HomePilot is organised into distinct development areas:

- **Firmware:** ESP32 embedded software developed using PlatformIO.
- **Backend:** Django REST Framework API and SQLite database.
- **Frontend:** Next.js web application providing the monitoring and control interface.
- **Documentation:** Technical explanations, architecture, hardware information, setup instructions and supporting research material.

This separation makes it easier to understand the responsibilities of each part while showing how they work together as one integrated IoT system.

## Documentation Approach

The documentation follows the development and engineering process behind HomePilot.

It focuses on:

1. **Design and architecture:** How the system was structured and why the different components were selected.
2. **Hardware integration:** How the ESP32, sensors, relay module and connected devices form the physical system.
3. **Software integration:** How the firmware, Django backend, database and Next.js frontend communicate.
4. **System functionality:** How environmental monitoring and remote device control are implemented.
5. **Development and evaluation:** The engineering decisions, integration considerations, challenges, limitations and opportunities for improvement.

The aim is to provide a clear technical account of the project while preserving the engineering knowledge and practical experience gained during its development.

## Getting Started

To explore HomePilot, start with the [main README](../README.md), continue with the [System Architecture](architecture/README.md), and then refer to the [Setup Guide](setup/README.md) for instructions on configuring and running the system.
