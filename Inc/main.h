/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define SFT_SW_Pin GPIO_PIN_4
#define SFT_SW_GPIO_Port GPIOA
#define SEL_SW_Pin GPIO_PIN_5
#define SEL_SW_GPIO_Port GPIOA
#define ENT_SW_Pin GPIO_PIN_6
#define ENT_SW_GPIO_Port GPIOA
#define INC_SW_Pin GPIO_PIN_7
#define INC_SW_GPIO_Port GPIOA
#define DB4_Pin GPIO_PIN_12
#define DB4_GPIO_Port GPIOB
#define DB6_Pin GPIO_PIN_14
#define DB6_GPIO_Port GPIOB
#define DB7_Pin GPIO_PIN_15
#define DB7_GPIO_Port GPIOB
#define ENCODER_Pin GPIO_PIN_8
#define ENCODER_GPIO_Port GPIOA
#define ENCODER_EXTI_IRQn EXTI9_5_IRQn
#define PROXIMITY_Pin GPIO_PIN_9
#define PROXIMITY_GPIO_Port GPIOA
#define PROXIMITY_EXTI_IRQn EXTI9_5_IRQn
#define RS_Pin GPIO_PIN_3
#define RS_GPIO_Port GPIOB
#define RW_Pin GPIO_PIN_4
#define RW_GPIO_Port GPIOB
#define E_Pin GPIO_PIN_8
#define E_GPIO_Port GPIOB
#define LED_Pin GPIO_PIN_13
#define LED_GPIO_Port GPIOC
#define DE_RE_Pin GPIO_PIN_1
#define DE_RE_GPIO_Port GPIOB
#define CAM_INT_Pin GPIO_PIN_9
#define CAM_INT_GPIO_Port GPIOB
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
