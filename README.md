# ESP32-S3 Air Quality Monitor

A custom indoor air-quality monitor with particulate, carbon-dioxide,
temperature, humidity, and pressure sensing; a round color display; and a
nine-pixel status gauge.

![Finished AQI monitor prototype](docs/images/aqi-monitor-prototype.jpg)

## What it does

- Measures PM1.0, PM2.5, and PM10 from a Plantower particulate sensor.
- Measures CO2 with an SCD40.
- Measures temperature, humidity, and pressure with BME280 and DHT11 sensors.
- Presents particulate, environment, and CO2 pages on a 240 x 240 GC9A01 display.
- Shows air-quality severity on a nine-pixel WS2812B arc.
- Provides physical controls for brightness, LED mode, screen, and detail view.

## Status

The Rev A prototype is assembled and the core sensors, display, buttons, and LED
effects have been brought up. This repository contains the KiCad design,
fabrication outputs, ESP-IDF firmware, a 3D board export, and enclosure CAD.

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
/docs/images   Web-ready prototype photos and engineering screenshots
/enclosure     SolidWorks sources and printable STL files
/firmware      ESP-IDF application and detailed bring-up notes
/production    BOM, positions, netlist, and fabrication archive
*.kicad_*      KiCad schematic and PCB sources
*.step         3D board export
```

## Build the firmware

Use ESP-IDF 6.x for the ESP32-S3:

```powershell
cd firmware
idf.py set-target esp32s3
idf.py build
```

For wiring, staged bring-up, flashing, controls, expected serial output, and the
battery-safety notes, see the [firmware guide](firmware/README.md).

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
