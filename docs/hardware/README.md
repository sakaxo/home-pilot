# HomePilot Hardware Documentation

## 1. Overview

The HomePilot hardware layer provides the physical interface between the embedded controller and the surrounding environment. It consists of an ESP32 development board, environmental sensors, a relay module and the electrical devices controlled by the system.

I designed this hardware arrangement to support two main functions:

1. **Environmental monitoring:** Collecting temperature, humidity and ambient-light readings.
2. **Remote device control:** Switching connected lighting and ventilation devices through relay outputs.

The ESP32 serves as the central controller, receiving sensor signals and communicating with the Django backend while controlling the connected electrical outputs.

## 2. Hardware Components

The following components form the physical hardware arrangement of HomePilot.

| Component                             | Image                                                                              | Function                                                                                   |
| ------------------------------------- | ---------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------ |
| ESP32 development board               | ![ESP32](../images/components/esp32-38pins.png)                                    | Main controller responsible for sensor acquisition, Wi-Fi communication and relay control. |
| DHT11 temperature and humidity sensor | ![DHT11](../images/components/dht11-temperature-and-humidity-modul-14197-17-B.jpg) | Measures environmental temperature and relative humidity.                                  |
| LDR ambient-light module              | ![LDR](../images/components/ldr.jpg)                                               | Provides an analogue reading corresponding to ambient-light intensity.                     |
| Two-channel relay module              | ![Relay](../images/components/relay.webp)                                          | Provides the switching interface for the lighting and fan circuits.                        |
| Bulb holder                           | ![Bulb holder](<../images/components/buld holder.jpg>)                             | Holds the lighting device and provides its electrical connection.                          |
| LED bulb                              | ![LED bulb](../images/components/LEDbulb_A65_E27_FR_P1-SPP.webp)                   | Serves as the remotely controlled lighting output.                                         |
| DC fan                                | ![DC fan](../images/components/dc-fun.jpg)                                         | Serves as the remotely controlled ventilation output.                                      |

### 2.1 ESP32 Development Board

The ESP32 is the main embedded controller in HomePilot. It connects the physical hardware to the software system through its GPIO interfaces and built-in Wi-Fi capability.

Its responsibilities include:

- Reading temperature and humidity from the DHT11 sensor.
- Acquiring analogue readings from the LDR module.
- Transmitting sensor measurements to the Django backend.
- Retrieving requested lighting and fan states from the backend.
- Controlling the relay module through its digital output pins.
- Reporting the output states applied by the firmware.

The ESP32 enables the hardware layer to operate as part of the larger HomePilot application rather than as an isolated electronic circuit.

### 2.2 DHT11 Temperature and Humidity Sensor

The DHT11 provides environmental temperature and relative-humidity measurements.

The sensor communicates with the ESP32 through a digital data connection. The firmware reads these values and submits them to the backend for storage and presentation on the dashboard.

This provides the environmental monitoring functionality of HomePilot.

### 2.3 LDR Ambient-Light Module

The light-dependent resistor (LDR) module is used to obtain information about the ambient lighting conditions within the environment.

Its output is connected to an analogue input on the ESP32. The firmware reads the analogue signal and transmits the resulting measurement to the backend.

The current implementation stores the raw analogue reading rather than converting it into a calibrated lux measurement.

### 2.4 Relay Module

The relay module provides the switching interface between the ESP32 and the connected electrical devices.

HomePilot uses relay outputs to control:

- The lighting circuit.
- The DC fan circuit.

The ESP32 controls the corresponding relay channels through separate GPIO outputs. When a user submits a device-control request through the dashboard, the backend communicates the desired state to the ESP32, which applies the corresponding output.

### 2.5 Connected Devices

The physical outputs of HomePilot are an LED lighting arrangement and a DC fan.

These devices demonstrate how the system extends beyond environmental monitoring to include remote interaction with physical electrical equipment.

The lighting and fan can be controlled independently through the web dashboard.

## 3. GPIO Pin Configuration

The ESP32 GPIO assignments are defined in the HomePilot firmware.

The following table presents the connections used by the embedded implementation.

| Hardware component  | ESP32 GPIO | Firmware definition                | Signal type    |
| ------------------- | ---------: | ---------------------------------- | -------------- |
| DHT11 data          |     GPIO 4 | `temperatureHumidityPin`, `DHTPIN` | Digital data   |
| LDR output          |    GPIO 32 | `lightSensorPin`                   | Analogue input |
| Light relay control |     GPIO 5 | `lightBulbRelayPin`                | Digital output |
| Fan relay control   |    GPIO 18 | `fanRelayPin`                      | Digital output |

These assignments provide the interface between the ESP32 firmware and the physical components.

### 3.1 Sensor connections

The DHT11 communicates through GPIO 4, allowing the ESP32 to retrieve temperature and humidity measurements.

The LDR module connects to GPIO 32, which the firmware uses as an analogue input to acquire ambient-light readings.

### 3.2 Relay connections

The lighting relay is controlled through GPIO 5, while GPIO 18 controls the fan relay.

The firmware defines the relay output states as:

```cpp
const int RELAY_ON = HIGH;
const int RELAY_OFF = LOW;
```

The relay control logic therefore uses an active-HIGH convention. The actual switching behaviour depends on the electrical characteristics and input polarity of the relay module.

The LDR measurement is a raw analogue count rather than a calibrated lux value. Its interpretation depends on the sensor module and the analogue input configuration.

## 4. Assembled HomePilot Prototype

The following photographs show the physical HomePilot prototype and its hardware arrangement.

| Prototype view 1                                                 | Prototype view 2                                                  |
| ---------------------------------------------------------------- | ----------------------------------------------------------------- |
| ![HomePilot prototype](<../images/prototype/hompilot setup.jpg>) | ![HomePilot prototype second view](../images/prototype/prot1.jpg) |

_Figure 1: Physical HomePilot prototype._

The assembled prototype brings together the ESP32, environmental sensors, relay module and connected output devices.

This physical implementation provides the foundation for the software integration described in the system architecture. Through the ESP32, the sensors and relay-controlled devices become accessible to the backend and web dashboard.

## 5. Hardware Integration and Operation

The hardware layer supports two complementary workflows.

### 5.1 Environmental monitoring

The DHT11 and LDR provide environmental measurements to the ESP32.

The ESP32 reads the sensor outputs and transmits the resulting information to the Django backend through Wi-Fi.

The backend stores the readings, allowing the Next.js dashboard to retrieve and present environmental information.

The hardware-to-software monitoring path is:

**DHT11 and LDR → ESP32 → Wi-Fi → Django Backend → Database → Dashboard**

### 5.2 Remote device control

The relay module connects the embedded controller to the lighting and fan circuits.

When a user changes a device state through the dashboard, the request is processed by the backend and made available to the ESP32.

The ESP32 retrieves the requested state and updates the corresponding relay-control GPIO output.

The control path is:

**Dashboard → Django Backend → ESP32 → Relay Module → Connected Device**

This arrangement allows HomePilot to combine environmental monitoring and remote physical device control within one integrated system.

## 6. Electrical Design Considerations

The hardware design involves both low-voltage electronic control and switched electrical loads.

The main control components include:

- ESP32 development board.
- DHT11 and LDR sensor modules.
- Relay module input connections.

The relay module provides the switching interface for the connected lighting and fan circuits.

The electrical arrangement must account for the characteristics of the relay module, its contact ratings, the connected loads and their respective power supplies.

When assembling or modifying the prototype, important considerations include:

- Confirming the relay module's active-HIGH or active-LOW input behaviour.
- Ensuring that the ESP32 and sensor modules use compatible supply voltages.
- Selecting relay contacts suitable for the connected load voltage and current.
- Maintaining appropriate separation between low-voltage control connections and switched-load wiring.
- Ensuring that the connected devices receive power from suitable supplies.

Where the lighting arrangement involves mains electricity, the wiring and relay installation must be handled and inspected by a suitably qualified person. The physical appearance of a prototype should not be used as a substitute for checking its electrical connections and ratings.

## 7. Device-State Feedback

HomePilot distinguishes between the state requested by the dashboard and the output state reported by the ESP32.

When a user requests a change, the ESP32 retrieves the desired state and writes the corresponding value to the relay-control GPIO.

It then reports the state it has applied to the backend.

This provides software-level feedback about the controller's output state. However, the current hardware arrangement does not include independent current sensors, relay-contact feedback, a fan tachometer or other sensors to confirm the actual operating condition of the connected devices.

This distinction is relevant when evaluating the system's remote-control functionality: the reported state represents the firmware's applied output value rather than an independently measured physical result.

## 8. Hardware Scope and Future Improvements

The current HomePilot hardware arrangement demonstrates the integration of environmental sensing, embedded control and relay-based device switching.

The architecture also provides opportunities for further hardware development, including:

- Adding calibrated ambient-light measurement.
- Introducing additional environmental sensors.
- Incorporating current or voltage sensing for connected loads.
- Adding physical feedback to confirm relay and device operation.
- Expanding the number of controllable devices.
- Improving the hardware enclosure and physical installation.
- Developing a more detailed electrical schematic and connection documentation.

These improvements could extend the monitoring capabilities, feedback mechanisms and physical robustness of the system.

## 9. Related Documentation

- [System Architecture](../architecture/README.md)
- [Firmware Documentation](../firmware/README.md)
- [Setup Guide](../setup/README.md)
- [Documentation Index](../README.md)
