/* HD44780 character LCD in 4-bit mode on one GPIO port (STM32 HAL).
 * Keeps the function names the application already uses. */
#ifndef LCD_HD44780_H
#define LCD_HD44780_H

#include <stddef.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"

/* Pins are HAL pin masks (GPIO_PIN_x) on `port`; RW is driven low (write only). */
void LiquidCrystal(GPIO_TypeDef *port, uint16_t rs, uint16_t rw, uint16_t en,
                   uint16_t d4, uint16_t d5, uint16_t d6, uint16_t d7);
void begin(uint8_t cols, uint8_t rows);
void clear(void);
void blink(void);
void noBlink(void);
void setCursor(uint8_t col, uint8_t row);
size_t print(char *str);

#endif
