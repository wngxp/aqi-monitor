# ESP32-S3 Air Quality Monitor

A custom indoor air-quality monitor with particulate, carbon-dioxide,
temperature, humidity, and pressure sensing; a round color display; a
nine-pixel status gauge; and an optional connected backend and mobile app.

![Finished AQI monitor prototype](docs/images/aqi-monitor-prototype.jpg)

## What it does

- Measures PM1.0, PM2.5, and PM10 from a Plantower particulate sensor.
- Measures CO2 with a Sensirion SCD40.
- Measures temperature, humidity, and pressure with BME280 and DHT11 sensors.
- Presents particulate, environment, and CO2 pages on a 240 x 240 GC9A01 display.
- Shows air-quality severity on a nine-pixel WS2812B arc.
- Provides physical controls for brightness, LED mode, screen, and detail view.
- Can send readings to a FastAPI/InfluxDB backend for history and mobile access.

## Status

The Rev A prototype is assembled and the core sensors, display, buttons, and LED
effects have been brought up. The repository combines the original connected
firmware, backend, and mobile application with the newer KiCad design,
fabrication outputs, documented ESP-IDF bring-up firmware, and enclosure CAD.

> [!CAUTION]
> Rev A has two known hardware limitations: the on-board Li-ion protection path
> is bypassed by the PCB routing, and `ADC_BATT` is connected to GPIO42, which is
> not ADC-capable on the ESP32-S3. Use a protected cell or external protection
> board and read the detailed warning in [`firmware/README.md`](firmware/README.md)
> before battery testing.

## Hardware

| Block | Part / interface |
| --- | --- |
| Controller | ESP32-S3-WROOM-1 |
| Particulates | Plantower sensor over UART |
| CO2 | Sensirion SCD40 over I2C |
| Environment | BME280 over I2C and DHT11 one-wire sensor |
| Display | GC9A01 240 x 240 round TFT with LVGL |
| Status light | Nine WS2812B addressable LEDs driven with RMT |
| Input | Four active-low buttons |

## Controls

| Button | Action |
| --- | --- |
| Brightness | Short press cycles LED brightness; hold toggles display theme |
| LED mode | Cycles gauge, breathing, RGB, pulse, wave, and solid modes |
| Screen | Cycles Particulates, Environment, and CO2 pages |
| Detail | Changes the highlighted reading on the current page |

## Repository layout

```text
/backend       FastAPI and InfluxDB data service
/deploy        Example deployment configuration
/docs/images   Prototype photos and engineering screenshots
/enclosure     SolidWorks sources and printable STL files
/firmware      Documented ESP-IDF hardware bring-up application
/main          Connected ESP-IDF application from the original repository
/mobile-app    Companion mobile application
/production    BOM, positions, netlist, and fabrication archive
*.kicad_*      KiCad schematic and PCB sources
*.step         3D board export
```

The root-level `CMakeLists.txt`, `main/`, and `dependencies.lock` form the
connected ESP-IDF application retained from the existing GitHub project. The
`firmware/` directory contains the newer hardware-focused bring-up application.

## Build the hardware firmware

Use ESP-IDF 6.x for the ESP32-S3:

```powershell
cd firmware
idf.py set-target esp32s3
idf.py build
```

For wiring, staged bring-up, flashing, controls, expected serial output, and the
battery-safety notes, see the [firmware guide](firmware/README.md).

## Connected backend

The FastAPI service accepts readings, stores them in InfluxDB, and exposes the
latest measurement and historical data.

| Method | Endpoint | Purpose |
| --- | --- | --- |
| `POST` | `/data` | Store an air-quality reading |
| `GET` | `/latest` | Return the most recent reading |
| `GET` | `/history?hours=24` | Return readings from a time window |

Example payload:

```json
{
  "temp_dht": 24.3,
  "humidity_dht": 55.1,
  "temp_bme": 24.7,
  "humidity_bme": 53.9,
  "pressure": 1008.6,
  "co2": 642,
  "pm1": 4,
  "pm25": 7,
  "pm10": 11
}
```

To run it locally, install `requirements.txt`, configure values based on
`deploy/aqi-monitor.env.example`, and start:

```powershell
uvicorn backend.app:app --host 0.0.0.0 --port 8000
```

## Prototype gallery

| Side and port access | Internal layout and removable battery pack |
| --- | --- |
| ![AQI monitor side view](docs/images/aqi-monitor-side.jpg) | ![AQI monitor internal layout](docs/images/aqi-monitor-internals.jpg) |

## Engineering views

### Electrical design

![AQI monitor KiCad schematic](docs/images/aqi-schematic.png)

| PCB model | Enclosure body |
| --- | --- |
| ![AQI monitor PCB in KiCad's 3D viewer](docs/images/aqi-pcb-3d.png) | ![AQI monitor enclosure body in SolidWorks](docs/images/aqi-solidworks-enclosure.png) |

## Known limitations

- The Rev A battery-protection routing must be corrected or externally protected.
- Battery-voltage sensing requires a hardware revision or rework.
- The enclosure shown here is a functional prototype rather than a finished
  consumer-product design.
