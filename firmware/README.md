# AQI monitor firmware

This is a staged board bring-up project for the custom ESP32-S3-WROOM-1 PCB.
Do not populate or test every subsystem at once: each stage establishes a
known-good foundation for the next one.

## Current status

| Stage | Status |
| --- | --- |
| MCU programming image | Flash and UART heartbeat verified; 16 MiB flash detected |
| Button diagnostics | Implemented for GPIO38..GPIO41 |
| I2C sensors | SCD40 and BME280 measurements implemented on GPIO2/GPIO1 |
| Display | GC9A01 240x240 LVGL dashboard implemented on GPIO15..18/GPIO8 |
| Plantower | Checksum-validated active-mode UART frames on GPIO12/GPIO13 |
| DHT11 | Timed one-wire reads implemented on GPIO9 |
| Status LEDs | Nine-pixel gauge and six animation modes over RMT on GPIO10 |
| Battery ADC | Blocked: `ADC_BATT` is routed to non-ADC GPIO42 |
| Battery and charging | **Do not attach an unprotected cell; see warning below** |
| Sensors and display | Bring-up in progress |

## Bring-up stages

1. **MCU and programming:** inspect the unpowered board, verify resistance and
   the 3.3 V rail, enter the ROM downloader, identify the chip, flash the
   minimal image, and observe its UART heartbeat.
2. **Battery and charging:** test the protected cell input, TP4056 charge
   states, power-path behavior, MT3608 5 V boost, TLV62569 3.3 V rail, and
   battery ADC calibration. This requires meter measurements before firmware
   uses the ADC.
3. **Peripherals:** test one interface at a time: buttons, I2C scan and sensors,
   particulate-sensor UART/control, addressable LEDs, DHT input, then TFT.

The current image reports chip information and a heartbeat on UART0 at 115200
baud, debounces the four active-low buttons, scans the I2C bus, starts periodic
SCD40 measurements, reads compensated BME280 temperature, humidity, and
pressure values, initializes a GC9A01 display, validates active Plantower UART
frames, reads a DHT11 at its required minimum interval, renders the three-page
dashboard, and drives all nine WS2812B LEDs as either a continuously resolved
air-quality gauge or an animation.

The GC9A01 dashboard corrects the panel's horizontal mirroring and uses LVGL
with antialiased Montserrat fonts. Its minimal interface uses a thin severity
arc, a subtle navy-to-black background gradient, off-white typography, and a
single status accent. The Environment page uses a temperature dial: 20--25 C
is green, lower temperatures move toward blue, and higher temperatures move
toward orange and red. The screen UI is intentionally independent from the
physical nine-LED gauge.

## Controls

| PCB button | Action |
| --- | --- |
| BRIGHTNESS / first button | Short press: LEDs off/low/medium/high; hold 0.8 s: light/dark screen theme |
| LED MODE / second button | Cycle gauge, breathing, RGB, pulse, wave, and solid modes |
| SCREEN | Cycle Particulates, Environment, and CO2 pages |
| DETAIL | Particulates: PM2.5/PM1.0/PM10 spotlight; Environment: DHT11/BME280; CO2: easter egg |

PM2.5 is good through 12 ug/m3, moderate through 35, sensitive through 55,
and unhealthy above 55. PM10 is good through 54 ug/m3, moderate through 154,
sensitive through 254, and unhealthy above 254. There is no standardized
ambient PM1 AQI, so its on-device status is explicitly indicative and reuses
the PM2.5 bands. CO2 is fresh through 800 ppm, acceptable through 1000, stuffy
through 1500, and ventilate above 1500. The gauge fills continuously up to
100 ug/m3 for PM1/PM2.5, 300 ug/m3 for PM10, or from 400 to 2000 ppm for CO2;
the final active LED is proportionally dimmed instead of rounding to a whole
segment. The gauge follows the selected particulate spotlight, follows CO2 on
the CO2 screen, and mirrors the selected DHT11/BME280 temperature dial on the
Environment screen. Temperature uses the same 0--40 C range and
blue/green/orange/red interpolation as the display.

## Battery-protection warning

The fabricated PCB netlist does not put Q2 (FS8205A) in series with the battery
negative path:

- J8 pin 2 (battery negative) is connected directly to board `GND`.
- Q2 pins 2, 3, 6, and 7 (the MOSFET source terminals) are also on `GND`.
- Q2 pins 1 and 8 (the joined drain terminals) form an otherwise isolated net.

That bypasses the DW01A/FS8205A disconnect path, so the onboard circuit cannot
provide overcharge, over-discharge, or overcurrent isolation. Stage 2 must use
either a protected 1-cell pack or an external 1S protection board unless the
PCB is reworked and electrically verified. The polyfuse does not replace
Li-ion overcharge/over-discharge protection.

R18 is 2 kOhm, which programs the TP4056 for approximately 0.6 A charging.
Confirm that the selected cell permits that charge current before testing.

## J1 programming connector

Pin numbering follows the KiCad PCB/netlist. Confirm the physical pin-1 marker
before connecting a cable.

| J1 pin | Board signal | ESP32-S3 signal |
| ---: | --- | --- |
| 1 | +3V3 | module supply rail |
| 2 | NRST | EN, active low |
| 3 | BOOT | GPIO0, active low during reset |
| 4 | DN | GPIO19 / USB D- |
| 5 | DP | GPIO20 / USB D+ |
| 6 | RX | GPIO44 / UART0 RX |
| 7 | TX | GPIO43 / UART0 TX |
| 8 | GND | ground |

For a 3.3 V USB-to-UART adapter, cross the data signals:

- adapter TX -> J1 RX (pin 6)
- adapter RX -> J1 TX (pin 7)
- adapter GND -> J1 GND (pin 8)

Do not connect the adapter's 5 V pin. Do not connect its 3.3 V pin when the PCB
is powered from another source. Many adapter 3.3 V outputs cannot supply an
ESP32 reliably; a current-limited bench supply is preferable for first power.

For first power, leave the battery disconnected and SW5 off. Before energizing
the board, check resistance from J1 +3V3 to GND; stop and inspect the PCB if it
looks like a hard short. Apply 3.3 V through a current-limited bench supply,
watch the current, and verify the rail at TP1 before connecting UART signals.

There is no DTR/RTS auto-reset pair on J1. Enter the ROM downloader manually:

1. Hold J1 BOOT (pin 3) to GND.
2. Briefly pull J1 NRST/EN (pin 2) to GND, then release it.
3. Release BOOT.
4. Run the `chip-id` command below.

## Build

From an ESP-IDF 6.x PowerShell:

```powershell
cd firmware
idf.py set-target esp32s3
idf.py build
```

From a normal PowerShell on the development machine, first activate the
installed ESP-IDF environment:

```powershell
. C:\Espressif\tools\Microsoft.v6.0.1.PowerShell_profile.ps1
cd firmware
idf.py set-target esp32s3
idf.py build
```

## Identify, flash, and monitor

Replace `COM5` if the adapter appears on another port.

```powershell
esptool --chip esp32s3 --port COM5 --baud 115200 chip-id
idf.py -p COM5 flash
idf.py -p COM5 monitor
```

Because reset is manual, `idf.py flash` may pause at `Connecting...`. Repeat
the BOOT/NRST sequence while it is trying to connect. Exit the monitor with
`Ctrl+]`.

Expected application output includes:

```text
AQI monitor: safe MCU bring-up image
No external peripherals are initialized
Stage 1 firmware is running.
heartbeat: uptime=...
```
