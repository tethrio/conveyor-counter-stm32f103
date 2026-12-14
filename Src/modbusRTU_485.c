/*
 * modbusRTU_485.c
 *
 *  Created on: 21-May-2019
 *      Author: Tethrio Technologies
 */

#include "modbusRTU_485.h"

uint16_t Crc_Calculation(uint8_t *buf,uint8_t no_of_byte)
{
	   uint8_t byte_count, bit_count;
	   uint16_t crc_const = 0xa001;                       // general polynomial.
	   uint16_t crc_cntinu = 0Xffff;                      // starting value.

	   for(byte_count = 0; byte_count < no_of_byte; byte_count++)
	   {
	      crc_cntinu = crc_cntinu ^ buf[byte_count];     // x-or operation.
	      for(bit_count = 0; bit_count < 8; bit_count++)
	      {
	         if((crc_cntinu & 0x0001) == 1)
	            crc_cntinu = (crc_cntinu >> 1) ^ crc_const;
	         else
	            crc_cntinu = crc_cntinu >> 1;
	      }
	   }
   // Note, this number has low and high bytes swapped, so use it accordingly (or swap bytes)
   return crc_cntinu;
}

void Modbus_send(uint8_t *data,uint8_t noOfData)
{
	HAL_UART_Transmit(&huart3, (uint8_t *)data, noOfData,1000);
}


bool Modbus_readCoilRegister(uint8_t slave_id,uint8_t funCode,uint16_t coilRegAdd,uint16_t qtyOfCoilReg,uint8_t *modRcv)
{
	uint8_t modBuff[20],modRes[20],rcvSize = 0;
	uint16_t crcData =0;

	memset(modRes,'\0',20);

	modBuff[0] = slave_id;
	modBuff[1] = funCode;
	modBuff[2] = (coilRegAdd >> 8) & 0xFF;
	modBuff[3] = coilRegAdd & 0xFF;
	modBuff[4] = (qtyOfCoilReg >>8) & 0xFF;
	modBuff[5] = qtyOfCoilReg & 0xFF;

	crcData = Crc_Calculation(modBuff,6);

	modBuff[6] = crcData & 0xFF;
	modBuff[7] = (crcData >>8) & 0xFF;

	HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_SET);
	Modbus_send(modBuff,8);
	HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_RESET);

	crcData =0;
	rcvSize = (uint8_t)readBuffer(modRes, sizeof modRes);

	if(rcvSize >= 5 && modRes[1] == funCode)
	{

		crcData = (modRes[rcvSize-1] << 8) | modRes[rcvSize-2];

		if(crcData == Crc_Calculation(modRes,rcvSize-2))
		{
			memcpy(modRcv,&modRes[3],modRes[2]);
			return true;
		}
		else
		{
			memset(modRcv,'\0',2);
			return false;
		}
	}
	else
	{
		memset(modRcv,'\0',2);
		return false;
	}
}

bool Modbus_writeCoilRegister(uint8_t slave_id,uint8_t funCode,uint16_t coilRegAdd,uint16_t writeData,uint8_t *modRcv)
{
	uint8_t modBuff[20],modRes1[20],rcvSize = 0;
	uint16_t crcData =0;

	memset(modBuff,'\0',20);
	memset(modRes1,'\0',20);

	modBuff[0] = slave_id;
	modBuff[1] = funCode;
	modBuff[2] = (coilRegAdd >> 8) & 0xFF;
	modBuff[3] = coilRegAdd & 0xFF;
	modBuff[4] = (writeData >>8) & 0xFF;
	modBuff[5] = writeData & 0xFF;

	crcData = Crc_Calculation(modBuff,6);

	modBuff[6] = crcData & 0xFF;
	modBuff[7] = (crcData >>8) & 0xFF;

	HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_SET);
	Modbus_send(modBuff,8);
	HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_RESET);
	crcData =0;
	rcvSize = (uint8_t)readBuffer(modRes1, sizeof modRes1);

	memcpy(modRcv,modRes1,rcvSize);

	if(rcvSize >= 5 && modRes1[1] == funCode)
	{

		crcData = (modRes1[rcvSize-1] << 8) | modRes1[rcvSize-2];

		if(crcData == Crc_Calculation(modRes1,rcvSize-2))
			return true;
		else return false;
	}
	else
		return false;
}



/* Copies up to maxLen bytes of the received frame into rBuff and returns the count. The frame is binary,
 * so callers must use this length, not strlen(). */
uint16_t readBuffer(char * rBuff, uint16_t maxLen)
{
	uint16_t tLen=Modbus_available();
	if(tLen > maxLen)
		tLen = maxLen;

	if(tLen)
	{
		Modbus_read(rBuff,tLen);
	}

	memset(rxBuf,0,BUFFER_SIZE);
	rxTail =rxHead = 0;
	return tLen;
}

static uint16_t Modbus_available(void)
{
   uint8_t tmp = rxTail;
   return (tmp >= rxHead) ? (tmp - rxHead) : (BUFFER_SIZE - rxHead + tmp);
}

uint16_t Modbus_read(uint8_t *buf, uint16_t len)
{
    uint16_t cnt=0;
    while ((rxHead != rxTail) && (cnt < len))
    {
      *buf++ = rxBuf[rxHead++];
       if (rxHead >= BUFFER_SIZE)
       {
        rxHead = 0;
       }
       cnt++;
    }
    return cnt;
}

void Modbus_RxInt(void)
{
	rxBuf[rxTail] = Rx_data3[0];

	if (++rxTail >= BUFFER_SIZE)
	{
		rxTail = 0;
	}

	HAL_UART_Receive_DMA(&huart3, Rx_data3, 1);
}


