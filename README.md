# Conveyor object counter on the STM32F103

Firmware for an industrial conveyor counting controller, written in 2019 and run on the production
line.

## The system

The conveyor belt has raised borders (cleats) at fixed spacing, which divide it into equal
compartments. At the start of the belt, objects fall onto it at random, so each compartment carries
a different number of them. A sensor detects the start of each compartment and sends a signal to
both the Cognex vision camera and this STM32 controller, so each compartment is one frame. The
camera is pre-programmed to count the objects in the frame visually and sends the number to the
controller over a serial link. The controller adds each compartment's count to a running total
until it reaches the set count, and shows the count, the encoder position and the trigger interval
on a 20x4 LCD.

Near the end of the belt the compartments pass under a closed enclosure with its own lights, so the camera
always sees the frame under the same lighting. After the end of the belt the objects fall into a
large collector bin.

![Animation of the line: objects drop from the feed into the belt compartments, the sensor signals each compartment, the camera in its lit enclosure counts the objects and the controller adds the count; the objects then fall into the collector bin](docs/system.gif)

*Illustration of the line, not to scale.*

A rotary encoder on the conveyor gives the belt position. The firmware converts the compartment length into
encoder pulses and raises a camera trigger output once per compartment. The operator sets the
target count, the encoder resolution, the belt travel per revolution and the compartment length from the
LCD menu with four keys; the settings are kept in internal flash.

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
| Compartment sensor input (falling-edge interrupt) | PA9 |
| Camera trigger output | PB9 |
| Camera serial link (count reply) | USART1 on PB6 TX, PB7 RX |
| Modbus RTU master, RS-485 | USART3 on PB10 TX, PB11 RX; PB1 drives DE and /RE |
| Status LED | PC13 |

## How the counting works in the firmware

The encoder gives `encoderPPR` pulses per revolution and the belt moves `dpr` centimetres per
revolution. The compartment length `camVision` (centimetres) becomes `camVision * encoderPPR / dpr`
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

Follow Tethrio on [LinkedIn](https://www.linkedin.com/company/145337401/).
