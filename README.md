# Portable Vaccine Temperature Monitor

A battery-powered monitor that sits in or next to a vaccine fridge and warns you when the temperature leaves the safe **2 to 8 °C** range. Built on an STM32G031 with bare-metal C (no HAL, no CubeMX), a ±0.1 °C TMP117 sensor, and a custom 4-layer PCB I designed in KiCad and had assembled by JLCPCB.

Built for CMPE 2750 (Embedded System Design) at NAIT, Fall 2026.

![PCB 3D view](images/pcb_3d_top.png)

<img src="images/temperature_states.jpg" width="700" alt="Six photos of the board showing safe, warning and alarm on both sides of the 2 to 8 °C range">
*Real readings on the finished board. Top: getting too warm. Bottom: getting too cold.*

## Demo

[▶ Watch the 2 minute demo](https://drive.google.com/file/d/1g9Bq5TM_9yWLe1mLdvYO_3ZFRQewQY7z/view?usp=sharing)

## How it works

The STM32 reads the TMP117 over I2C about twice a second and picks a state:

| State | Temperature | Output |
|---|---|---|
| Safe | 2 to 8 °C | Green LED |
| Warning | Within 1 °C outside the range | Yellow LED |
| Alarm | More than 1 °C outside the range | Red LED + buzzer |

The temperature, sensor ID check and current state also print to a serial terminal over UART (38400 baud).

## Breadboard prototype

First version on a NUCLEO-G031K8 with the TMP117 breakout, ST7735 display, status LEDs and buzzer, here showing the red alarm state.

<img src="images/breadboard_prototype.jpg" width="400">

## Hardware

- **STM32G031K8** (LQFP-32), started on a NUCLEO-G031K8, then moved to the bare chip on my PCB
- **TMP117** temperature sensor, ±0.1 °C, I2C
- **ST7735** 1.8" color TFT display, SPI
- Green, yellow and red status LEDs
- Active buzzer driven through an MMBT3904 NPN transistor, since a GPIO can't safely source the current
- **TP4056** USB-C Li-ion charger module
- **TLV75533** 3.3 V LDO regulator
- 32.768 kHz crystal for the RTC

## Firmware

All bare-metal C against the RM0444 register map, written in SEGGER Embedded Studio. My own libraries in `Lib/`:

- `gpio` pin modes, alternate functions, open-drain
- `clock` 64 MHz PLL setup (the board currently runs on the default 16 MHz HSI, which is plenty for this)
- `i2c` I2C2 at 100 kHz for the TMP117
- `spi` SPI1 at 4 MHz for the display
- `usart` USART1 for the serial terminal
- `st7735` display driver

The TMP117 temperature register is 1 LSB = 1/128 °C, so the firmware converts it to milli-degrees and compares against the thresholds in integer math. No floats needed.

## PCB

4-layer board designed in KiCad, assembled by JLCPCB. I left the headers and the charger module off the assembly order and hand-soldered them myself. Gerbers, BOM and placement files are in `pcb/VaccineTempMonitor/portable_vaccine_monitor/`.

- The TMP117 sits on a narrow tab at the top of the board, away from the MCU and regulator, so their heat doesn't skew the reading
- Mute, reset and on/off switches, plus SWD and UART headers for programming and debugging
- Test points on 3V3, VSYS, GND, SCL, SDA and the TMP117 alert pin for bring-up
- 100k/100k divider on the battery into PA5 so the MCU can measure battery voltage

![Schematic](images/schematic.png)

**Bottom side**, with the TP4056 charger module footprint and the board label:

![PCB bottom 3D view](images/pcb_3d_bottom.png)

## Power budget

Worked out from the datasheets before picking the regulator:

| Part | Current |
|---|---|
| STM32 at 64 MHz | ~7 mA |
| ST7735 with backlight | ~30 mA |
| One LED | ~20 mA |
| TMP117 | ~3.5 µA |
| **Normal total** | **~57 mA** |
| Buzzer (alarm only) | +30 mA |

The TLV75533 handles up to 500 mA, so there's lots of headroom. A 1000 mAh battery should give roughly 17 hours (estimated, not measured yet).

## Things I ran into

**Pins changed between the Nucleo and my board.** On the Nucleo I printed to the terminal through the ST-Link's virtual COM port. My board has no ST-Link, so I moved the UART to USART1 on PB6/PB7 and broke it out to a header (J3) for a USB-to-UART adapter. The LEDs and buzzer moved pins too, so the firmware had to follow the PCB, not the breadboard.

**No footprint for the TP4056 module.** KiCad doesn't ship one for the USB-C TP4056 board, so I measured it and made my own footprint (`vaccine_monitor_lib.pretty`).

**The display had to physically fit.** I measured the ST7735 module and matched its outline on the PCB so the screen lines up with the board.

**I2C needs open-drain.** I learned this the hard way on my [fitness tracker](https://github.com/AbdulhamidSiad04/stm32-fitness-watch), so here both I2C pins are set to open-drain from the start.

## Status

Board assembled, flashed and tested in November 2026. All components work as expected.

- [x] TMP117 reading temperature over I2C
- [x] Safe / warning / alarm state logic with LEDs and buzzer
- [x] ST7735 display running over SPI (color test)
- [x] Custom 4-layer PCB assembled and brought up
- [ ] Show the temperature and state on the display
- [ ] Log every out-of-range event to flash with an RTC timestamp
- [ ] Low-power Stop mode between readings for longer battery life

## Repo layout

| Folder | What's in it |
|---|---|
| `Lib/` | My bare-metal peripheral and display drivers |
| `software/` | SEGGER project and `main.c` |
| `pcb/` | KiCad project, gerbers, BOM and placement files |
| `_research/` | Project proposal |
| `_datasheets/` | Datasheets for every part |

