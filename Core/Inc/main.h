/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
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
#include "stm32h7xx_hal.h"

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
#define LED_BLUE_Pin GPIO_PIN_3
#define LED_BLUE_GPIO_Port GPIOE
#define LED_YELLOW_Pin GPIO_PIN_5
#define LED_YELLOW_GPIO_Port GPIOE
#define LED_WHITE_Pin GPIO_PIN_4
#define LED_WHITE_GPIO_Port GPIOA
#define LED_RED_Pin GPIO_PIN_2
#define LED_RED_GPIO_Port GPIOB
#define LED_GREEN_Pin GPIO_PIN_12
#define LED_GREEN_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* ==================== BSP LED 抽象宏 ==================== */
#define LED_ON  1
#define LED_OFF 0

#define LED_GREEN(x)  HAL_GPIO_WritePin(LED_GREEN_GPIO_Port,  LED_GREEN_Pin,  (x) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define LED_YELLOW(x) HAL_GPIO_WritePin(LED_YELLOW_GPIO_Port, LED_YELLOW_Pin, (x) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define LED_WHITE(x)  HAL_GPIO_WritePin(LED_WHITE_GPIO_Port,  LED_WHITE_Pin,  (x) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define LED_RED(x)    HAL_GPIO_WritePin(LED_RED_GPIO_Port,    LED_RED_Pin,    (x) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define LED_BLUE(x)   HAL_GPIO_WritePin(LED_BLUE_GPIO_Port,   LED_BLUE_Pin,   (x) ? GPIO_PIN_SET : GPIO_PIN_RESET)
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
