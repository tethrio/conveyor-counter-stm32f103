/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2019 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/*
 * LCD RS pin to PB4
 * LCD R/W pin to PB5
 * LCD En pin to PB8
 * LCD D4 pin to PB12
 * LCD D5 pin to PB13
 * LCD D6 pin to PB14
 * LCD D7 pin to PB15
 * 10K resistor:
 * ends to +5V and ground
 * wiper to LCD VO pin (pin 3)*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stdlib.h"
#include "lcd_hd44780.h"
#include <stdbool.h>
#include <string.h>
#include "modbusRTU_485.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LCD_PORT GPIOB

#define LCD_RS	GPIO_PIN_4
#define LCD_RW	GPIO_PIN_5
#define LCD_EN	GPIO_PIN_8

#define LCD_DB4	GPIO_PIN_12
#define LCD_DB5	GPIO_PIN_13
#define LCD_DB6	GPIO_PIN_14
#define LCD_DB7	GPIO_PIN_15


#define SET_CNT_LOC		0x800FC00
#define	ENC_PPR_LOC	    0x800FC04
#define	DPR_LOC	    	0x800FC08
#define	CAM_VSN_LOC	    0x800FC0C

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart1_rx;
DMA_HandleTypeDef hdma_usart2_rx;
DMA_HandleTypeDef hdma_usart3_rx;
TIM_HandleTypeDef htim1;


/*Variable used for Erase procedure*/
static FLASH_EraseInitTypeDef EraseInitStruct;
uint32_t Address = 0, PAGEError = 0;
/* USER CODE BEGIN PV */
uint32_t enc_cnt=0;
uint16_t db_cnt =0;
//uint16_t db_cnt =0;
int8_t x_menu = 0;
uint8_t menu_level = 0;
bool updateMenu_flag = 1,updateSubMenu_flag = 0;

/*cam serial parameter*/
char Rx_data1[2];
char camBuf[20];
static char rxBuf1[128];
static uint16_t rxHead1,rxTail1;
/* Menu Parameters */
uint32_t setCount = 100, encoderPPR = 500, dpr=10, camVision = 20, crntCount = 0,intCount=0;
uint32_t maxCnt=0;
uint8_t DG[5] = {0,0,0,0,0},maxDG[5] = {9,9,9,9,9};
uint8_t maxShift,shift=0;
char menuStr[19];
char str[20];
char tmpStr[10];
char i=0,j=0;
uint8_t shiftCord=0;
bool readCam = true,updateLCD=false,updateProcess=false;
uint16_t lcdTime=0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_TIM1_Init(void);

/* USER CODE BEGIN PFP */
void extProcessInterrupt(uint16_t GPIO_Pin);
void lcdMenu();
void updateMenu(int8_t x);
void updateSubMenu(int8_t x);
void numToDigit(uint16_t num);
uint32_t digitToNum(uint8_t dg4,uint8_t dg3,uint8_t dg2,uint8_t dg1,uint8_t dg0) ;
void updatePara(uint8_t rawNo);

uint32_t Flash_Read(uint32_t flashAdd);
void Flash_Write(uint32_t flashAdd, uint32_t fdata1,uint32_t fdata2,uint32_t fdata3,uint32_t fdata4);
void FLASH_PageErase(uint32_t PageAddress);

void Cam_RxInt(void);
void Cam_readBuffer(char *CamData);
uint16_t Cam_read(uint8_t *buf, uint16_t len);
static uint16_t Cam_available(void);
void Cam_send(uint8_t *data,uint8_t noOfData);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{

  UNUSED(GPIO_Pin);
  extProcessInterrupt(ENCODER_Pin);
  __HAL_GPIO_EXTI_CLEAR_IT(GPIO_Pin);

}

extern void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  /* Prevent unused argument(s) compilation warning */
  UNUSED(huart);
  /* NOTE: This function Should not be modified, when the callback is needed,
           the HAL_UART_RxCpltCallback could be implemented in the user file
   */
   if (huart->Instance == USART1)  //current UART
   {
	   Cam_RxInt();
   }

   if (huart->Instance == USART3)  //current UART
   {
	   Modbus_RxInt();
   }
}


void extProcessInterrupt(uint16_t GPIO_Pin)
{
	if(GPIO_Pin == ENCODER_Pin)
	{
		++enc_cnt;
		if(enc_cnt >= maxCnt)enc_cnt=0;

		//if(++enc_cnt >= intCount)

		if(enc_cnt%intCount == 0)
		{
			//enc_cnt=0;
//			HAL_GPIO_WritePin(CAM_INT_GPIO_Port, CAM_INT_Pin, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(CAM_INT_GPIO_Port, CAM_INT_Pin, GPIO_PIN_SET);
			HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);

			readCam = true;
		}
	 }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */
  

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();


  if(Flash_Read(SET_CNT_LOC) == 0xFFFFFFFF || Flash_Read(ENC_PPR_LOC) == 0xFFFFFFFF || Flash_Read(DPR_LOC) == 0xFFFFFFFF || Flash_Read(CAM_VSN_LOC) == 0xFFFFFFFF)
	  Flash_Write(SET_CNT_LOC,setCount,encoderPPR,dpr,camVision);
  else
  {
	  setCount = Flash_Read(SET_CNT_LOC);
	  encoderPPR = Flash_Read(ENC_PPR_LOC);
	  dpr = Flash_Read(DPR_LOC);
	  camVision = Flash_Read(CAM_VSN_LOC);
  }

//  intCount = (camVision*encoderPPR)/dpr;
//  maxCnt = (0xFFFFFFFF / encoderPPR) * encoderPPR;
  /* USER CODE BEGIN 2 */

  LiquidCrystal(LCD_PORT, LCD_RS, LCD_RW, LCD_EN, LCD_DB4, LCD_DB5, LCD_DB6, LCD_DB7);
  begin(20,4);
  HAL_Delay(1000);

//  print("  CONVEYOR COUNTER  ");

  /* EXTI interrupt init*/


  intCount = (camVision*encoderPPR)/dpr;
  maxCnt = (0xFFFFFFFF / encoderPPR) * encoderPPR;
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
  enc_cnt = 0;
  crntCount =0;

  HAL_UART_Receive_DMA(&huart1, Rx_data1, 1);
  HAL_UART_Receive_DMA(&huart3, Rx_data3, 1);
  Cam_readBuffer(camBuf);

	char* temp;
	char  tempData[10];

	setCursor(0,0);
	print("  CONVEYOR COUNTER  ");

	setCursor(0,1);
	memset(str,0,20);
	snprintf(str,20,"Count: %8lu",crntCount);
	print(str);
	for(i=0; i<(20-strlen(str)); i++) print(" ");

	setCursor(0,2);
	memset(str,0,20);
	snprintf(str,20,"Encoder: %8lu",enc_cnt);
	print(str);
	for(i=0; i<(20-strlen(str)); i++) print(" ");

	setCursor(0,3);
	memset(str,0,20);
	snprintf(str,20,"Trigger: %8lu",intCount);
	print(str);
	for(i=0; i<(20-strlen(str)); i++) print(" ");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */


  while (1)
  {
//	  HAL_GPIO_WritePin(CAM_INT_GPIO_Port, CAM_INT_Pin, GPIO_PIN_SET);

	  HAL_GPIO_WritePin(CAM_INT_GPIO_Port, CAM_INT_Pin, GPIO_PIN_RESET);
	 if(!HAL_GPIO_ReadPin(SEL_SW_GPIO_Port, SEL_SW_Pin) && !HAL_GPIO_ReadPin(SFT_SW_GPIO_Port, SFT_SW_Pin))
	 {
		 HAL_Delay(1);
		if(++db_cnt >= 10)
		 {
			 db_cnt=0;
			 lcdMenu();
		 }
	 }
	 else if(!HAL_GPIO_ReadPin(INC_SW_GPIO_Port, INC_SW_Pin))
	 {
		 HAL_Delay(1);
		if(++db_cnt >= 45)
		 {
			 db_cnt=0;
			 enc_cnt=0;
			 crntCount=0;
			 setCursor(0,1);
			 memset(str,0,20);
			 snprintf(str,20,"Count: %8lu",crntCount);
			 print(str);
			 for(i=0; i<(20-strlen(str)); i++) print(" ");
		 }
	 }
	 else
	 {
		 db_cnt=0;
		 setCursor(0,2);
		 memset(str,0,20);
		 snprintf(str,20,"Encoder: %8lu",enc_cnt);
		 print(str);
		 for(i=0; i<(20-strlen(str)); i++) print(" ");
	 }



	 if(readCam == true && updateProcess == 0)
	 {
		updateProcess = 1;
		readCam = false;
		HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);
		memset(camBuf,0,20);
		Cam_readBuffer(camBuf);
		/*
		setCursor(0,3);
		memset(str,0,20);
		snprintf(str,20,"%s",camBuf);
		print(str);
		for(i=0; i<(20-strlen(str)); i++) print(" ");
		*/
		temp = strstr(camBuf,"count=");

		 if(temp != NULL)
		 {
			    memset(tempData,0,10);
			    memcpy(tempData , temp+6 , strlen(camBuf)-7);
			    /*
				setCursor(0,3);
				memset(str,0,20);
				snprintf(str,20,"%s",tempData);
				print(str);
				for(i=0; i<(20-strlen(str)); i++) print(" ");
				*/
			    uint16_t tCount=0;

				tCount = atoi(tempData);

			    if(tCount > 0  && crntCount < setCount)
			    {
			    	crntCount += tCount;
					setCursor(0,1);
					memset(str,0,20);
					snprintf(str,20,"Count: %8lu",crntCount);
					print(str);
					for(i=0; i<(20-strlen(str)); i++) print(" ");
			    }

		 }
		 else
			 updateLCD = false;

		 updateProcess = 0;
	 }


//	 if(Modbus_writeCoilRegister(0x01,0x06,0x0001,0x4562,temp))
//	 {
//		 snprintf(str,20,"Writed..");
//		 setCursor(0,3);
//		 print(str);
//	 }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

void Cam_send(uint8_t *data,uint8_t noOfData)
{
	HAL_UART_Transmit(&huart1, (uint8_t *)data, noOfData,100);
}

static uint16_t Cam_available(void)
{
   uint8_t tmp = rxTail1;
   return (tmp >= rxHead1) ? (tmp - rxHead1) : (128 - rxHead1 + tmp);
}


uint16_t Cam_read(uint8_t *buf, uint16_t len)
{
    uint16_t cnt=0;
    while ((rxHead1 != rxTail1) && (cnt < len))
    {
      *buf++ = rxBuf1[rxHead1++];
       if (rxHead1 >= 128)
       {
        rxHead1 = 0;
       }
       cnt++;
    }
    return cnt;
}

void Cam_readBuffer(char *CamData)
{
	uint16_t tLen1=Cam_available();

	if(tLen1)
	{
		Cam_read(CamData,tLen1);
	}

	memset(rxBuf1,0,128);
	rxTail1 =rxHead1 = 0;
}

void Cam_RxInt(void)
{
	rxBuf1[rxTail1] = Rx_data1[0];

	if (++rxTail1 >= 128)
	{
		rxTail1 = 0;
	}

	HAL_UART_Receive_DMA(&huart1, Rx_data1, 1);
}


void lcdMenu()
{
	clear();
	updateMenu_flag =1;
	shift = 0;
	x_menu =0;
	db_cnt =0;
	menu_level=0;
	while(1)
	{
		if(updateMenu_flag == 1)
		{
			updateMenu_flag =0;
			updateMenu(x_menu);
		}

		if(updateSubMenu_flag == 1)
		{
			updateSubMenu_flag =0;
			updateSubMenu(x_menu);
		}

		 if(!HAL_GPIO_ReadPin(SEL_SW_GPIO_Port, SEL_SW_Pin) && !HAL_GPIO_ReadPin(SFT_SW_GPIO_Port, SFT_SW_Pin))
		 {
			 HAL_Delay(1);
			if(++db_cnt >= 150)
			 {
				 db_cnt=0;
				 clear();
				 noBlink();
					setCursor(0,0);
					print("  CONVEYOR COUNTER  ");
				setCursor(0,1);
				memset(str,0,20);
				snprintf(str,20,"Count: %8lu",crntCount);
				print(str);
				for(i=0; i<(20-strlen(str)); i++) print(" ");

				setCursor(0,2);
				memset(str,0,20);
				snprintf(str,20,"Encoder: %8lu",enc_cnt);
				print(str);
				for(i=0; i<(20-strlen(str)); i++) print(" ");

				setCursor(0,3);
				memset(str,0,20);
				snprintf(str,20,"Trigger: %8lu",intCount);
				print(str);
				for(i=0; i<(20-strlen(str)); i++) print(" ");
				updateLCD = true;
				break;
			 }
		 }
		 else if(!HAL_GPIO_ReadPin(SEL_SW_GPIO_Port, SEL_SW_Pin))
		 {
			 HAL_Delay(1);
			 if(++db_cnt >= 15)
			 {
				 db_cnt=0;
				 if(menu_level == 0 || menu_level == 1)
				 {
					 updateMenu_flag = 1;
					 if(++x_menu>3)x_menu = 0;
					 noBlink();
				 }
			 }
		 }
		 else if(!HAL_GPIO_ReadPin(SFT_SW_GPIO_Port, SFT_SW_Pin))
		 {
			 HAL_Delay(1);
			 if(++db_cnt >= 50)
			 {
				 db_cnt=0;
				 if(menu_level == 1)
				 {
					shift++;
					if(shift > maxShift) shift =0;
					updateSubMenu_flag = 1;
				 }
			 }
		 }
		 else if(!HAL_GPIO_ReadPin(INC_SW_GPIO_Port, INC_SW_Pin))
		 {
			 HAL_Delay(1);
			if(++db_cnt >= 15)
			 {
				 db_cnt=0;
				 if(menu_level == 1)
				 {
					 if (shift == 0)
					 {
					    if (++DG[0] > 9) DG[0] = 0;
					 }
					 else if (shift == 1)
					 {
					    if (++DG[1] > 9) DG[1] = 0;
					 }
					 else if (shift == 2)
					 {
					   if (++DG[2] > 9) DG[2] = 0;
					 }
					 else if (shift == 3)
					 {
					   if (++DG[3] > 9) DG[3] = 0;
					 }
					 else if (shift == 4)
					 {
					   if (++DG[4] > 9) DG[4] = 0;
					 }

					/*
					if (DG[4] > maxDG[4] && maxShift >= 4)
		              DG[4] = 0;

		            if (DG[4] >= maxDG[4] && maxShift >= 3)
		            {
		              if (DG[3] > maxDG[3])
		                DG[3] = 0;
		            }

		            if (DG[4] >= maxDG[4] && DG[3] >= maxDG[3] && maxShift >= 2)
		            {
		              if (DG[2] > maxDG[2])
		                DG[2] = 0;
		            }

					if (DG[4] >= maxDG[4] && DG[3] >= maxDG[3] && DG[2] >= maxDG[2] && maxShift >= 1)
		            {
		              if (DG[1] > maxDG[1])
		                DG[1] = 0;
		            }

					if (DG[4] >= maxDG[4] && DG[3] >= maxDG[3] && DG[2] >= maxDG[2] && DG[1] >= maxDG[1] && maxShift >= 0)
		            {
		              if (DG[0] > maxDG[0])
		                DG[0] = 0;
		            }*/

					 //updateMenu_flag = 1;

					 switch(x_menu)
					 {
					 	 case 0:
					 	 setCount = digitToNum(DG[4],DG[3],DG[2],DG[1],DG[0]);
						 setCursor(1,1);
						 snprintf(menuStr,19,"Set Count: %05lu",setCount);
					     print(menuStr);
						 for(i=0; i<(19-strlen(menuStr)); i++) print(" ");
					 	 break;

					 	 case 1:
					 	 encoderPPR = digitToNum(DG[4],DG[3],DG[2],DG[1],DG[0]);
						 setCursor(1,2);
						 snprintf(menuStr,19,"Encoder PPR: %04lu",encoderPPR);
					     print(menuStr);
						 for(i=0; i<(19-strlen(menuStr)); i++) print(" ");
					 	 break;

					 	 case 2:
					 	 dpr = digitToNum(DG[4],DG[3],DG[2],DG[1],DG[0]);
						 setCursor(1,3);
						 snprintf(menuStr,19,"DPR: %03lu cm",dpr);
					     print(menuStr);
						 for(i=0; i<(19-strlen(menuStr)); i++) print(" ");
					 	 break;

					 	 case 3:
					 	 camVision = digitToNum(DG[4],DG[3],DG[2],DG[1],DG[0]);
						 setCursor(1,3);
						 snprintf(menuStr,19,"Cam Vision: %03lu cm",camVision);
					     print(menuStr);
						 for(i=0; i<(19-strlen(menuStr)); i++) print(" ");
					 	 break;
					 }
					 updateSubMenu(x_menu);
					 //noBlink();
				 }
			 }
		 }
		 else if(!HAL_GPIO_ReadPin(ENT_SW_GPIO_Port, ENT_SW_Pin))
		 {
			 HAL_Delay(1);
			if(++db_cnt >= 50)
			 {
				 db_cnt=0;
				 menu_level++;

				 if(menu_level == 1)
				 {
					 updatePara(x_menu);
					 updateSubMenu_flag = 1;

				 }
				 if(menu_level >= 2)
				 {
					Flash_Write(SET_CNT_LOC,setCount,encoderPPR,dpr,camVision);
					menu_level = 0;
					updateMenu_flag = 1;
					noBlink();
					intCount = (camVision*encoderPPR)/dpr;
					maxCnt = (0xFFFFFFFF / encoderPPR) * encoderPPR;
				 }


			 }
		 }
		 else db_cnt=0;
	}
}

void updateMenu(int8_t x)
{

	setCursor(0,0);
	print("      -:Menu:-      ");
	setCursor(0,1);
	print(" ");
	setCursor(0,2);
	print(" ");
	setCursor(0,3);
	print(" ");

	switch(x)
	{
		case 0:
		setCursor(0,1);
		print(">");

		for(j = 1; j<=3; j++)
		{
		  setCursor(1,j);
		  if(j == 1)
			  snprintf(menuStr,19,"Set Count: %05lu",setCount);
		  else if(j == 2)
			  snprintf(menuStr,19,"Encoder PPR: %04lu",encoderPPR);
		  else if(j == 3)
			  snprintf(menuStr,19,"DPR: %03lu cm",dpr);
		  print(menuStr);
		  for(i=0; i<(19-strlen(menuStr)); i++) print(" ");
		}
		break;

		case 1:
		setCursor(0,2);
		print(">");

		for(j = 1; j<=3; j++)
		{
		  setCursor(1,j);
		  if(j == 1)
			  snprintf(menuStr,19,"Set Count: %05lu",setCount);
		  else if(j == 2)
			  snprintf(menuStr,19,"Encoder PPR: %04lu",encoderPPR);
		  else if(j == 3)
			  snprintf(menuStr,19,"DPR: %03lu cm",dpr);
		  print(menuStr);
		  for(i=0; i<(19-strlen(menuStr)); i++) print(" ");
		}
		break;

		case 2:
		setCursor(0,3);
		print(">");

		for(j = 1; j<=3; j++)
		{
		  setCursor(1,j);
		  if(j == 1)
			  snprintf(menuStr,19,"Set Count: %05lu",setCount);
		  else if(j == 2)
			  snprintf(menuStr,19,"Encoder PPR: %04lu",encoderPPR);
		  else if(j == 3)
			  snprintf(menuStr,19,"DPR: %03lu cm",dpr);
		  print(menuStr);
		  for(i=0; i<(19-strlen(menuStr)); i++) print(" ");
		}
		break;

		case 3:
		setCursor(0,3);
		print(">");

		for(j = 1; j<=3; j++)
		{
		  setCursor(1,j);
		  if(j == 1)
			  snprintf(menuStr,19,"Encoder PPR: %04lu",encoderPPR);
		  else if(j == 2)
			  snprintf(menuStr,19,"DPR: %03lu cm",dpr);
		  else if(j == 3)
			  snprintf(menuStr,19,"Cam Vision: %03lu cm",camVision);
		  print(menuStr);
		  for(i=0; i<(19-strlen(menuStr)); i++) print(" ");
		}
		break;
	}
}

void updatePara(uint8_t rawNo)
{
	shift=0;
	maxDG[0] =maxDG[1] = maxDG[2]= maxDG[3]= maxDG[4]=9;
	switch(rawNo)
	{
		case 0:
		numToDigit(setCount);
		maxShift=4;
		shiftCord = 16;
		break;

		case 1:
	    numToDigit(encoderPPR);
	    maxShift=3;
	    shiftCord = 17;
		break;

		case 2:
		numToDigit(dpr);
		maxShift=2;
		shiftCord = 8;
		break;

		case 3:
	    numToDigit(camVision);
	    maxShift=2;
	    shiftCord = 15;
		break;
	}
}


void updateSubMenu(int8_t x)
{
	uint8_t s_t = shiftCord-shift;
	switch(x)
	{
		case 0:
		setCursor(s_t,1);
		blink();
		break;

		case 1:
		setCursor(s_t,2);
		blink();
		break;

		case 2:
		setCursor(s_t,3);
		blink();
		break;

		case 3:
		setCursor(s_t,3);
		blink();
		break;
	}
}


void numToDigit(uint16_t num) //converts 1234 into 1,2,3,4
{
  uint8_t x = 0;

  for (x = 0; x < 5 ; x++)
  {
    DG[x] = num % 10;
    num /= 10;
  }
}

//digits to number
uint32_t digitToNum(uint8_t dg4,uint8_t dg3,uint8_t dg2,uint8_t dg1,uint8_t dg0) //converts 1,2,3,4 into 1234
{
  uint32_t  number=0;
  dg4 *= 10;
  dg4 += dg3;
  dg2 *= 10;
  dg2 += dg1;

  number = dg4;
  number *= 100;
  number += dg2;

  number*= 10;
  number+= dg0;
  return number;
}



void Flash_Write(uint32_t flashAdd, uint32_t fdata1,uint32_t fdata2,uint32_t fdata3,uint32_t fdata4)
{
	  HAL_FLASH_Unlock();

	  EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGES;
	  EraseInitStruct.PageAddress = flashAdd;
	  EraseInitStruct.NbPages     = 1;

	  HAL_FLASHEx_Erase(&EraseInitStruct, &PAGEError);

	  HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, flashAdd, fdata1);
	  HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, flashAdd+4, fdata2);
	  HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, flashAdd+8, fdata3);
	  HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, flashAdd+12, fdata4);

	  HAL_FLASH_Lock();
}

uint32_t Flash_Read(uint32_t flashAdd)
{
	uint32_t flashData;
	flashData = *(uint32_t*)flashAdd;
	return flashData;
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
//external clock with PLL 8x9 = 72 Mhz
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the CPU, AHB and APB busses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB busses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

//internal clock 8 Mhz
//void SystemClock_Config(void)
//{
//  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
//  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
//
//  /**Initializes the CPU, AHB and APB busses clocks
//  */
//  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
//  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
//  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
//  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
//  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
//  {
//    Error_Handler();
//  }
//  /**Initializes the CPU, AHB and APB busses clocks
//  */
//  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
//                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
//  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
//  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
//  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
//  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
//
//  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
//  {
//    Error_Handler();
//  }
//}


//internal clock with PLL X 9 = 8x9 = 72Mhz
//void SystemClock_Config(void)
//{
//  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
//  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
//
//  /** Initializes the CPU, AHB and APB busses clocks
//  */
//  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
//  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
//  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
//  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
//  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
//  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
//  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
//  {
//    Error_Handler();
//  }
//  /** Initializes the CPU, AHB and APB busses clocks
//  */
//  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
//                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
//  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
//  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
//  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
//  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
//
//  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
//  {
//    Error_Handler();
//  }
//}
/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 38400;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/** 
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void) 
{
  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 1, 1);
  HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);
  /* DMA1_Channel5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);
  /* DMA1_Channel6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel6_IRQn, 1, 2);
  HAL_NVIC_EnableIRQ(DMA1_Channel6_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, DB4_Pin|GPIO_PIN_13|DB6_Pin|DB7_Pin 
                          |RS_Pin|RW_Pin|E_Pin, GPIO_PIN_RESET);

  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_RESET);


  /*Configure GPIO pins : SFT_SW_Pin SEL_SW_Pin ENT_SW_Pin INC_SW_Pin */
  GPIO_InitStruct.Pin = SFT_SW_Pin|SEL_SW_Pin|ENT_SW_Pin|INC_SW_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : DB4_Pin DB6_Pin DB7_Pin RS_Pin 
                           RW_Pin */
  GPIO_InitStruct.Pin = DB4_Pin|DB6_Pin|DB7_Pin|RS_Pin 
                          |RW_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PB13 E_Pin */
  GPIO_InitStruct.Pin = GPIO_PIN_13|E_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : ENCODER_Pin PROXIMITY_Pin */
  GPIO_InitStruct.Pin = ENCODER_Pin|PROXIMITY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : LED_Pin */
  GPIO_InitStruct.Pin = LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : Modbus DE_RE_Pin */
  GPIO_InitStruct.Pin = DE_RE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(DE_RE_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : CAM_INT_Pin */
  GPIO_InitStruct.Pin = CAM_INT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(CAM_INT_GPIO_Port, &GPIO_InitStruct);
  HAL_GPIO_WritePin(CAM_INT_GPIO_Port, CAM_INT_Pin, GPIO_PIN_SET);
//  /* EXTI interrupt init*/
//  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
//  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

}

static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

	  TIM_Encoder_InitTypeDef sConfig = {0};
	  TIM_MasterConfigTypeDef sMasterConfig = {0};

	  /* USER CODE BEGIN TIM1_Init 1 */

	  /* USER CODE END TIM1_Init 1 */
	  htim1.Instance = TIM1;
	  htim1.Init.Prescaler = 0;
	  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
	  htim1.Init.Period = 65535;
	  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	  htim1.Init.RepetitionCounter = 0;
	  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
	  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
	  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
	  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
	  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
	  sConfig.IC1Filter = 10;
	  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
	  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
	  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
	  sConfig.IC2Filter = 10;
	  if (HAL_TIM_Encoder_Init(&htim1, &sConfig) != HAL_OK)
	  {
	    Error_Handler();
	  }
	  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
	  {
	    Error_Handler();
	  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */

}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */

  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{ 
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
