/* HD44780 character LCD in 4-bit mode, write only, timed delays (no busy-flag reads). */
#include "lcd_hd44780.h"

static GPIO_TypeDef *lcd_port;
static uint16_t pin_rs, pin_en, pin_d[4];
static uint8_t lcd_rows = 2, lcd_cols = 16, lcd_control;

static void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000u);
    while (DWT->CYCCNT - start < cycles) {
    }
}

static void write_nibble(uint8_t nibble)
{
    for (unsigned i = 0; i < 4u; i++) {
        HAL_GPIO_WritePin(lcd_port, pin_d[i], (nibble >> i) & 1u ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
    HAL_GPIO_WritePin(lcd_port, pin_en, GPIO_PIN_SET);
    delay_us(1);
    HAL_GPIO_WritePin(lcd_port, pin_en, GPIO_PIN_RESET);
    delay_us(50); /* longest normal command takes 37 us */
}

static void send(uint8_t value, int is_data)
{
    HAL_GPIO_WritePin(lcd_port, pin_rs, is_data ? GPIO_PIN_SET : GPIO_PIN_RESET);
    write_nibble((uint8_t)(value >> 4));
    write_nibble((uint8_t)(value & 0x0Fu));
}

void LiquidCrystal(GPIO_TypeDef *port, uint16_t rs, uint16_t rw, uint16_t en,
                   uint16_t d4, uint16_t d5, uint16_t d6, uint16_t d7)
{
    lcd_port = port;
    pin_rs = rs;
    pin_en = en;
    pin_d[0] = d4;
    pin_d[1] = d5;
    pin_d[2] = d6;
    pin_d[3] = d7;

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = rs | rw | en | d4 | d5 | d6 | d7;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(port, &gpio);
    HAL_GPIO_WritePin(port, rw | rs | en, GPIO_PIN_RESET);
}

void begin(uint8_t cols, uint8_t rows)
{
    lcd_cols = cols;
    lcd_rows = rows;
    HAL_Delay(50); /* power-on wait */
    /* Reset sequence into 4-bit mode (HD44780 datasheet, figure 24). */
    HAL_GPIO_WritePin(lcd_port, pin_rs, GPIO_PIN_RESET);
    write_nibble(0x03);
    delay_us(4500);
    write_nibble(0x03);
    delay_us(150);
    write_nibble(0x03);
    write_nibble(0x02);
    send((uint8_t)(0x20u | (rows > 1u ? 0x08u : 0u)), 0); /* 4-bit, lines, 5x8 font */
    lcd_control = 0x04;                                     /* display on, cursor and blink off */
    send((uint8_t)(0x08u | lcd_control), 0);
    clear();
    send(0x06, 0); /* entry mode: increment, no shift */
}

void clear(void)
{
    send(0x01, 0);
    delay_us(2000); /* clear takes 1.52 ms */
}

void blink(void)
{
    lcd_control |= 0x01u;
    send((uint8_t)(0x08u | lcd_control), 0);
}

void noBlink(void)
{
    lcd_control &= (uint8_t)~0x01u;
    send((uint8_t)(0x08u | lcd_control), 0);
}

void setCursor(uint8_t col, uint8_t row)
{
    static const uint8_t row_offset[4] = {0x00, 0x40, 0x14, 0x54};
    if (row >= lcd_rows) {
        row = (uint8_t)(lcd_rows - 1u);
    }
    if (col >= lcd_cols) {
        col = (uint8_t)(lcd_cols - 1u);
    }
    send((uint8_t)(0x80u | (row_offset[row & 3u] + col)), 0);
}

size_t print(char *str)
{
    size_t n = 0;
    while (str[n] != '\0') {
        send((uint8_t)str[n], 1);
        n++;
    }
    return n;
}
