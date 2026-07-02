/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lsm6dsox_reg.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "LSM6DSO.h"
#include "OLED.h"
#include "cmsis_os2.h"

#include "Com_debug.h"
#include "AI.h"
#include "ESP8266.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif
PUTCHAR_PROTOTYPE
{
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}

/* 灵敏度常量 (LSM6DSO模块已定义，这里仅保留用于计算) */
#define XL_SENS_2G      0.061f    /* mg/LSB */
#define G_SENS_500DPS   17.50f    /* mdps/LSB */
#define DEG_TO_RAD      0.0174533f
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* ---- LSM6DSO模块句柄 ---- */
LSM6DSO_HandleTypeDef hlsm6dso;
uint8_t fifo_buf_a[FIFO_MAX_FRAMES * FIFO_FRAME_SIZE];
uint8_t fifo_buf_b[FIFO_MAX_FRAMES * FIFO_FRAME_SIZE];

/* ---- OLED显示相关 ---- */
OLED_DispHandleTypeDef holed;
float oled_display_faz = 0.0f;

extern osThreadId_t DataParseTaskHandle;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_FREERTOS_Init(void);
/* USER CODE BEGIN PFP */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  MX_TIM2_Init();
  MX_I2C4_Init();
  MX_USART6_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_Delay(100);

  OLED_DispInit(&holed, &hi2c4);
  //OLED_DispDrawString(&holed, 0, 0, "System Init...");
  //OLED_DispDrawString(&holed, 0, 8, "LSM6DSO Init");

    /* 初始化LSM6DSO模块句柄 */
  hlsm6dso.hi2c = &hi2c1;
  hlsm6dso.fifo_write_ptr = fifo_buf_a;
  hlsm6dso.fifo_read_ptr = fifo_buf_b;
  hlsm6dso.fifo_frame_cnt = 0;
  hlsm6dso.fifo_ready = 0;
  hlsm6dso.dma_busy = 0;
  hlsm6dso.ovf_count = 0;
  hlsm6dso.err_count = 0;
  hlsm6dso.pending_depth = 0;

  /* 初始化官方驱动上下文 */
  hlsm6dso.ctx.write_reg = LSM6DSO_I2C_WriteReg;
  hlsm6dso.ctx.read_reg  = LSM6DSO_I2C_ReadReg;
  hlsm6dso.ctx.handle    = hlsm6dso.hi2c;

  printf("\n LSM6DSO FIFO DMA Staring (official driver)\n ");

  /* 校验器件 ID */
  uint8_t whoami = 0;
  if (LSM6DSO_GetDeviceID(&hlsm6dso, &whoami) || whoami != LSM6DSOX_ID) {
    printf("WHO_AM_I FAILED: 0x%02X\r\n", whoami);
    //OLED_DispClear(&holed);
    OLED_DispDrawString(&holed, 0, 4, "WHO_AM_I FAILED,PLEASE RESTART");
    OLED_DispRefresh(&holed);
    Error_Handler();
  }

  /* 传感器初始化 */
  if (LSM6DSO_Init(&hlsm6dso)) 
  {
    printf("LSM6DSO Init FAILED!\r\n");
    Error_Handler();
  }
  printf("\n Init OK: Acc 6667Hz FS=2g, Gyro=OFF, FIFO mode\r\n");
  OLED_DispDrawString(&holed, 0, 16, "LSM6DSO Init OK");

  /* 初始化OLED模块 */

  OLED_DispRefresh(&holed);
  //printf("OLED Init OK\r\n");

  /* 初始化AI模块（false = 现场学习模式） */
  OLED_DispDrawString(&holed, 0, 24, "AI Init...    ");
  OLED_DispRefresh(&holed);
  AI_Init(false);
  OLED_DispDrawString(&holed, 0, 32, "AI OK        ");
  OLED_DispRefresh(&holed);

  /* 初始化ESP8266 MQTT网络（阻塞式，约22秒） */
  ESP8266_Start_Receive();
  OLED_DispDrawString(&holed, 0, 40, "ESP8266 Init ");
  OLED_DispRefresh(&holed);

  OLED_DispClear(&holed);
  HAL_Delay(500);

  ESP8266_MQTT_Init(&holed);

  /* 系统正常启动，点亮绿灯 */

  LED_GREEN(LED_ON);
  printf("TIM2 started @50Hz, waiting...\r\n");

  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();  /* Call init function for freertos objects (in cmsis_os2.c) */
  MX_FREERTOS_Init();

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /* 业务逻辑已移到 freertos.c 的 StartDefaultTask 中 */
    osDelay(100);
  }
  
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 25;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
  if (hi2c->Instance == I2C1) {
    LSM6DSO_DMARxCpltCallback(&hlsm6dso);
    if (DataParseTaskHandle != NULL) {
      osThreadFlagsSet(DataParseTaskHandle, 0x01);
    }
  }

}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
  if (hi2c->Instance == I2C1) {
    LSM6DSO_I2CErrorCallback(&hlsm6dso);
    if (__HAL_I2C_GET_FLAG(hi2c, I2C_FLAG_BERR)) __HAL_I2C_CLEAR_FLAG(hi2c, I2C_FLAG_BERR);
    if (__HAL_I2C_GET_FLAG(hi2c, I2C_FLAG_OVR))  __HAL_I2C_CLEAR_FLAG(hi2c, I2C_FLAG_OVR);
    if (__HAL_I2C_GET_FLAG(hi2c, I2C_FLAG_ARLO)) __HAL_I2C_CLEAR_FLAG(hi2c, I2C_FLAG_ARLO);
    if (__HAL_I2C_GET_FLAG(hi2c, I2C_FLAG_TIMEOUT)) __HAL_I2C_CLEAR_FLAG(hi2c, I2C_FLAG_TIMEOUT);
  }
    if (hi2c->Instance == I2C4) {
    if (__HAL_I2C_GET_FLAG(hi2c, I2C_FLAG_BERR)) __HAL_I2C_CLEAR_FLAG(hi2c, I2C_FLAG_BERR);
    if (__HAL_I2C_GET_FLAG(hi2c, I2C_FLAG_OVR))  __HAL_I2C_CLEAR_FLAG(hi2c, I2C_FLAG_OVR);
    if (__HAL_I2C_GET_FLAG(hi2c, I2C_FLAG_ARLO)) __HAL_I2C_CLEAR_FLAG(hi2c, I2C_FLAG_ARLO);
    if (__HAL_I2C_GET_FLAG(hi2c, I2C_FLAG_TIMEOUT)) __HAL_I2C_CLEAR_FLAG(hi2c, I2C_FLAG_TIMEOUT);
  }
}
/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  LED_RED(LED_ON);
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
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
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
