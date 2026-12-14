# Conveyor object counter on the STM32F103

Firmware for a conveyor counting controller with camera triggering, written in 2019 for an
industrial line and run on the production hardware. A rotary encoder on the conveyor measures
travel, and every set distance the firmware pulses a trigger output to a vision camera, which
reports back over a serial link. The operator sets the count and the encoder and camera parameters
from a 20x4 LCD menu with four keys; the settings are kept in internal flash. The project also
contains a Modbus RTU master for RS-485 (read and write of coils and registers with CRC checks),
which this build does not call.

This is the original project with light changes for publication, listed below. It has not been run
on hardware since those changes.

## Hardware

STM32F103C8T6 (Cortex-M3, 64 KB flash, 20 KB RAM), 72 MHz from an 8 MHz crystal.

| Function | Pins |
|---|---|
| 20x4 HD44780 LCD, 4-bit | PB4 RS, PB5 RW, PB8 E, PB12 to PB15 D4 to D7 |
| Keys: shift, select, enter, increment | PA4, PA5, PA6, PA7 |
| Conveyor encoder | PA8 |
| Proximity sensor input (falling-edge interrupt) | PA9 |
| Camera trigger output | PB9 |
| Camera serial link | USART1 on PB6 TX, PB7 RX |
| Modbus RTU master, RS-485 | USART3 on PB10 TX, PB11 RX; PB1 drives DE and /RE |
| Status LED | PC13 |

## How the triggering works

The encoder gives `encoderPPR` pulses per revolution and the conveyor moves `dpr` millimetres per
revolution. The firmware converts the camera spacing `camVision` (millimetres) into encoder pulses,
`camVision * encoderPPR / dpr`, and pulses the trigger output each time that many pulses have
passed. The main loop reads the camera's reply from USART1 and updates the count on the LCD. All
four values are set from the menu and stored in flash; the increment key held down resets the count.

## Build

```console
sudo apt install gcc-arm-none-eabi
make          # build/conveyor-counter.elf, .bin and .hex
make flash    # needs st-flash and an ST-LINK
```

`ObjectCounting.ioc` is the STM32CubeMX configuration the HAL setup code was generated from. CI
builds the firmware on every change.

## Changes for publication

- The original LCD driver was a port of the Arduino LiquidCrystal library with no licence, so it was
  replaced with a small HD44780 driver written for this repository (`lcd_hd44780.c`), with the same
  function names.
- In the Modbus module, responses are binary but their length was taken with `strlen()`, so a
  response containing a zero byte failed its CRC check. `readBuffer()` now returns the byte count, limited to the
  caller's buffer size.
- The start-up screen shows a neutral title instead of the customer's name.
- The Makefile builds with `-fcommon`, because the 2019 code defines variables in a header, which
  current GCC rejects by default.

## Licence

The application code (`Src/main.c` user sections, `Src/modbusRTU_485.*`, `Src/lcd_hd44780.c`,
`Inc/lcd_hd44780.h`) is MIT, see `LICENSE`. The STM32 HAL, CMSIS and CubeMX-generated parts keep
the STMicroelectronics and Arm licences in their file headers.
