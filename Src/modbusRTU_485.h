/*
 * modbusRTU_485.h
 *
 *  Created on: 21-May-2019
 *      Author: Tethrio Technologies
 */

#ifndef MODBUSRTU_485_H_
#define MODBUSRTU_485_H_

#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_uart.h"
#include "stm32f1xx_hal_gpio.h"
#include <string.h>
#include <stdbool.h>


#define DE_RE_Pin GPIO_PIN_1
#define DE_RE_GPIO_Port GPIOB
#define BUFFER_SIZE 128

#define READ_HOLDING_REG		0x03
#define READ_COIL				0x01
#define	READ_DISCRETE_INPUTS	0x02
#define READ_INPUT_REG			0x04
#define WRITE_INPUT_REG			0x06



extern UART_HandleTypeDef huart3;
uint8_t Rx_data3[2];
static uint8_t rxBuf[BUFFER_SIZE];
static uint16_t rxHead,rxTail;
int8_t crc_low, crc_high;


uint16_t Crc_Calculation(uint8_t *buf,uint8_t no_of_byte);
uint16_t Modbus_read(uint8_t *buf, uint16_t len);
static uint16_t Modbus_available(void);
void Modbus_RxInt(void);
uint16_t readBuffer(char * rBuff, uint16_t maxLen);
void Modbus_send(uint8_t *data,uint8_t noOfData);
bool Modbus_readCoilRegister(uint8_t slave_id,uint8_t funCode,uint16_t coilRegAdd,uint16_t qtyOfCoilReg,uint8_t *modRcv);
bool Modbus_writeCoilRegister(uint8_t slave_id,uint8_t funCode,uint16_t coilRegAdd,uint16_t writeData,uint8_t *modRcv);
#endif /* MODBUSRTU_485_H_ */
