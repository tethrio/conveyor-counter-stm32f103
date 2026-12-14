# Conveyor object counter on the STM32F103

Firmware for an industrial conveyor counting controller, written in 2019 and run on the production
line. Objects travel on a conveyor belt past a Cognex vision camera. The controller divides the belt
into windows of a set length, measured with a rotary encoder on the conveyor, and triggers the
camera once per window. The camera counts the objects in that window and sends the number back over
a serial link; the controller adds it to a running total until it reaches the set count. The
operator sets the count, the encoder resolution, the belt travel per revolution and the window
length from a 20x4 LCD menu with four keys; the settings are kept in internal flash.

The project also contains a Modbus RTU master for RS-485 (read and write of coils and registers
with CRC checks), which this build does not call.

This is the original project with light changes for publication, listed below. It has not been run
on hardware since those changes.

## Hardware

STM32F103C8T6 (Cortex-M3, 64 KB flash, 20 KB RAM), 72 MHz from an 8 MHz crystal.

| Function | Pins |
|---|---|
| 20x4 HD44780 LCD, 4-bit | PB4 RS, PB5 RW, PB8 E, PB12 to PB15 D4 to D7 |
| Keys: shift, select, enter, increment | PA4, PA5, PA6, PA7 |
| Conveyor encoder | PA8 |
| Sensor input (falling-edge interrupt) | PA9 |
| Camera trigger output | PB9 |
| Camera serial link (count reply) | USART1 on PB6 TX, PB7 RX |
| Modbus RTU master, RS-485 | USART3 on PB10 TX, PB11 RX; PB1 drives DE and /RE |
| Status LED | PC13 |

## How the counting works

The encoder gives `encoderPPR` pulses per revolution and the belt moves `dpr` centimetres per
revolution. The window length `camVision` (centimetres) becomes `camVision * encoderPPR / dpr`
encoder pulses. Each time that many pulses have passed, the firmware raises the camera trigger
output and sets a flag. The main loop then reads the camera's reply from USART1, looks for
`count=N`, and adds N to the total shown on the LCD, as long as the total is below the set count.
Holding the increment key resets the total.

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
