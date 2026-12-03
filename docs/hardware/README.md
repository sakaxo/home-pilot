# Hardware

HomePilot is built around an ESP32 development board, two environmental sensors, a two-channel relay module and two switched loads. This page describes what the repository identifies, how the firmware uses each pin, and what still requires physical verification.

> **Safety.** The prototype includes a bulb holder and an LED bulb, which may involve mains voltage. The repository contains no schematic, bill of materials, contact rating or supply specification. Do not infer mains wiring from photographs, and do not energize a circuit until it has been inspected by a qualified person.

## 1. Components

| Component | Image | Role |
|---|---|---|
| ESP32 development board | ![ESP32](<../images/components/esp32-38pins.png>) | Main controller: Wi-Fi, sensor input, relay outputs |
| DHT11 temperature and humidity module | ![DHT11](<../images/components/dht11-temperature-and-humidity-modul-14197-17-B.jpg>) | Temperature and relative-humidity sensing |
| LDR ambient-light module | ![LDR](<../images/components/ldr.jpg>) | Raw ambient-light measurement on an ADC pin |
| 2-channel relay module | ![Relay](<../images/components/relay.webp>) | Low-voltage switching of the light and fan circuits |
| Bulb holder | ![Bulb holder](<../images/components/buld holder.jpg>) | Physical mounting and connection for the bulb |
| LED bulb | ![LED bulb](<../images/components/LEDbulb_A65_E27_FR_P1-SPP.webp>) | Controlled lighting load |
| DC fan | ![DC fan](<../images/components/dc-fun.jpg>) | Controlled ventilation load |

The component categories and firmware usage are identifiable from the repository. Exact board variants, module models and electrical ratings are **not verified**; the repository contains no datasheet, purchase record or silkscreen transcription.

## 2. Pin connections

The firmware is the authoritative source for the GPIO assignments:

| Function | GPIO | Firmware definition | Signal |
|---|---:|---|---|
| DHT11 data | 4 | `temperatureHumidityPin`, `DHTPIN` | Single-wire digital data |
| LDR output | 32 | `lightSensorPin` | Analogue input |
| Light relay control | 5 | `lightBulbRelayPin` | Digital output |
| Fan relay control | 18 | `fanRelayPin` | Digital output |

The firmware sets the relay pins as outputs and drives them **active HIGH**:

```cpp
const int RELAY_ON = HIGH;
const int RELAY_OFF = LOW;
```

An active-LOW relay module would need those constants swapped. The actual module polarity is **not verified**. The firmware does not configure ADC resolution or attenuation, so the LDR value is a raw count, not lux.

## 3. Assembled prototype

| Prototype view 1 | Prototype view 2 |
|---|---|
| ![HomePilot prototype](<../images/prototype/hompilot setup.jpg>) | ![Prototype second view](<../images/prototype/prot1.jpg>) |

The photographs show that an assembled build exists. They are not a schematic and do not reliably establish wire colours, terminal numbers, supply rails or connector positions.

## 4. Wiring status

The repository contains:

- the firmware GPIO definitions;
- component images;
- two prototype photographs;
- no schematic, netlist, continuity record or labelled wiring photograph.

Every connection therefore has the status **firmware-defined, physical wiring not verified**. In particular:

- The relay module's input polarity and channel-to-load mapping are assumed.
- The DHT11 and LDR module supply voltages are assumed to match the ESP32 board.
- The relay contact rating, load voltage and load current are not recorded.
- The low-voltage control side and the switched-load side must remain electrically isolated as the relay module intends.

## 5. Electrical considerations

A relay design normally has two domains:

1. **Low-voltage control:** ESP32, sensor modules and relay inputs.
2. **Switched load:** relay contacts, bulb or fan, and the load supply.

The relay is intended to isolate these domains. That isolation depends on the specific module's construction, PCB spacing, optocoupler (if present), contact rating and wiring. None of those details is recorded.

Before connecting a load:

- verify the relay module's active level with a multimeter;
- confirm the contact rating exceeds the load;
- confirm the load supply and wiring;
- keep mains-adjacent work away from the low-voltage side and have it inspected by a qualified person;
- do not rely on the dashboard's “reported” state as proof that the output is safe or off.

The firmware provides no current sensing, limit switch, opto-feedback or fan tachometer. Control is open-loop.

## 6. Related documentation

- [Architecture](../architecture/README.md)
- [Firmware](../firmware/README.md)
- [Setup](../setup/README.md)
- [Documentation index](../README.md)
