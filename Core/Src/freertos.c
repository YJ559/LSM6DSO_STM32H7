/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "LSM6DSO.h"
#include "OLED.h"
#include "AI.h"
#include "ESP8266.h"
#include "Com_debug.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
/* 这些变量在main.c中已经定义，这里声明为extern来共享 */
extern LSM6DSO_HandleTypeDef hlsm6dso;
extern OLED_DispHandleTypeDef holed;
extern float oled_display_faz;


AccelDataBlock_t AccelBlock;

/* 内核对象：信号量 */
osSemaphoreId_t SensorAcqSem;

/* 内核对象：互斥量 */
osMutexId_t I2C1Mutex;
osMutexId_t I2C4Mutex;

/* 任务句柄（非static，以便中断中访问） */
osThreadId_t SensorAcqTaskHandle;
osThreadId_t DataParseTaskHandle;
osThreadId_t AITaskHandle;
osThreadId_t ESP8266TaskHandle;

/* 内核对象：printf 线程安全互斥锁 */
osMutexId_t PrintfMutex = NULL;

/* AI诊断显示状态（AITask写入，DefaultTask读取） */
struct {
    uint8_t is_anomaly;
    uint8_t similarity;
} ai_display_state;

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void StartSensorAcqTask(void *argument);
void StartDataParseTask(void *argument);
void StartAITask(void *argument);
void StartESP8266Task(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationIdleHook(void);
void vApplicationTickHook(void);
void vApplicationStackOverflowHook(xTaskHandle xTask, char *pcTaskName);
void vApplicationMallocFailedHook(void);

/* USER CODE BEGIN 2 */
void vApplicationIdleHook( void )
{
   /* vApplicationIdleHook() will only be called if configUSE_IDLE_HOOK is set
   to 1 in FreeRTOSConfig.h. It will be called on each iteration of the idle
   task. It is essential that code added to this hook function never attempts
   to block in any way (for example, call xQueueReceive() with a block time
   specified, or call vTaskDelay()). If the application makes use of the
   vTaskDelete() API function (as this demo application does) then it is also
   important that vApplicationIdleHook() is permitted to return to its calling
   function, because it is the responsibility of the idle task to clean up
   memory allocated by the kernel to any task that has since been deleted. */
}
/* USER CODE END 2 */

/* USER CODE BEGIN 3 */
void vApplicationTickHook( void )
{
   /* This function will be called by each tick interrupt if
   configUSE_TICK_HOOK is set to 1 in FreeRTOSConfig.h. User code can be
   added here, but the tick hook is called from an interrupt context, so
   code must not attempt to block, and only the interrupt safe FreeRTOS API
   functions can be used (those that end in FromISR()). */
}
/* USER CODE END 3 */

/* USER CODE BEGIN 4 */
void vApplicationStackOverflowHook(xTaskHandle xTask, char *pcTaskName)
{

/* Run time stack overflow checking is performed if 
configCHECK_FOR_ STACK _ OVERFLOW is defined to 1 or 2. 
This hook function is called if a stack overflow is detected.
 */
   printf("[STACK OVERFLOW] Task: %s\r\n", pcTaskName);
   while(1) {}
}
/* USER CODE END 4 */

/* USER CODE BEGIN 5 */
void vApplicationMallocFailedHook(void)
{
   /* vApplicationMallocFailedHook() will only be called if
   configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h. It is a hook
   function that will get called if a call to pvPortMalloc() fails.
   pvPortMalloc() is called internally by the kernel whenever a task, queue,
   timer or semaphore is created. It is also called by various parts of the
   demo application. If heap_1.c or heap_2.c are used, then the size of the
   heap available to pvPortMalloc() is defined by configTOTAL_HEAP_SIZE in
   FreeRTOSConfig.h, and the xPortGetFreeHeapSize() API function can be used
   to query the size of free heap space that remains (although it does not
   provide information on how the remaining heap might be fragmented). */
}
/* USER CODE END 5 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* 创建互斥量 */
  I2C1Mutex = osMutexNew(NULL);
  I2C4Mutex = osMutexNew(NULL);
  PrintfMutex = osMutexNew(NULL);
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */

  /* 创建信号量：二值信号量，初始值0 */
  SensorAcqSem = osSemaphoreNew(1, 0, NULL);

  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */

  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  // 创建SensorAcqTask：优先级高，堆栈512字 
  osThreadAttr_t SensorAcqTaskAttr = {.name = "SensorAcq",
    .stack_size = 512 * 4,
    .priority = osPriorityHigh};
   SensorAcqTaskHandle = osThreadNew(StartSensorAcqTask, NULL, &SensorAcqTaskAttr);

  // 创建DataParseTask：优先级高于AI，堆栈512字 
  osThreadAttr_t DataParseTaskAttr = {.name = "DataParse",
    .stack_size = 512 * 4,
    .priority = osPriorityAboveNormal };
  DataParseTaskHandle = osThreadNew(StartDataParseTask, NULL, &DataParseTaskAttr);

  // 创建AITask：优先级普通，堆栈4096字
  osThreadAttr_t AITaskAttr = {.name = "AITask",
    .stack_size = 4096 * 4,
    .priority = osPriorityNormal };

  AITaskHandle = osThreadNew(StartAITask, NULL, &AITaskAttr);
  
  // 创建ESP8266Task：优先级低于AI，堆栈768字
  osThreadAttr_t ESP8266TaskAttr = {.name = "ESP8266",
     .stack_size = 768 * 4,
     .priority = osPriorityBelowNormal };

  ESP8266TaskHandle = osThreadNew(StartESP8266Task, NULL, &ESP8266TaskAttr);

  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  while(1)
  {

    if (!AI_Is_Learning_Done())
    {
      osDelay(300);
      OLED_DispDisplayLearning(&holed, AI_Get_Learn_Count());

    }
    else
    {
      osDelay(200);
      OLED_DispDisplayAI(&holed, ai_display_state.is_anomaly, ai_display_state.similarity, oled_display_faz);
    }
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

// 传感器采集任务：负责读取FIFO和启动DMA 
void StartSensorAcqTask(void *argument)
{
  while(1)
  {
    osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);//等待中断触发标志位，调用DMA读取数据

    LED_YELLOW(LED_ON);//任务开始， 打开黄灯

    if (!hlsm6dso.dma_busy) //判断DMA是否正在读取数据，如果没有则读取数据
    {
      uint16_t fifo_depth = 0;
      if (LSM6DSO_GetFIFOLevel(&hlsm6dso, &fifo_depth) == 0)
      {
        uint16_t total_frames = fifo_depth / 3;//计算FIFO中数据的帧数
        
        if (total_frames > 0 && total_frames <= FIFO_MAX_FRAMES) //判断FIFO中数据的帧数是否在有效范围内
        {
          hlsm6dso.dma_busy = 1;//设置DMA为正在读取数据状态
          hlsm6dso.pending_depth = total_frames;
          //启动DMA读取数据，并判断读取是否成功，失败则将
          if (LSM6DSO_StartFIFODMARead(&hlsm6dso, total_frames) != HAL_OK)
          {
            hlsm6dso.dma_busy = 0;
            hlsm6dso.err_count++;
          }
        }
      }
      else
      {
        hlsm6dso.err_count++;
      }
    }

    LED_YELLOW(LED_OFF);
  }
}

// 数据解析任务：DMA完成后解析全量帧，通知defaultTask显示
void StartDataParseTask(void *argument)
{
  while(1)
  {
    osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);//等待SensorAcqTask触发标志位

    LED_WHITE(LED_ON);//任务开始， 打开白色灯
    //判断fifo_ready标志位是否为1，如果为1则解析数据
    if (hlsm6dso.fifo_ready)
    {
      hlsm6dso.fifo_ready = 0;//复位fifo_ready标志位

      uint16_t n = hlsm6dso.fifo_frame_cnt;//获取FIFO中数据的帧数
      if (n > 0)
      {
        AccelBlock.frame_count = n;//更新数据帧数

        for (uint16_t i = 0; i < n; i++)
        {
          int16_t ax, ay, az;
          LSM6DSO_ParseAccelFrame(&hlsm6dso.fifo_read_ptr[i * FIFO_FRAME_SIZE],
                                  &ax, &ay, &az);//解析FIFO中的数据
          AccelBlock.ax[i] = ax * 0.061f / 1000.0f * 9.80665f;
          AccelBlock.ay[i] = ay * 0.061f / 1000.0f * 9.80665f;
          AccelBlock.az[i] = az * 0.061f / 1000.0f * 9.80665f;
          //printf("X=%.3f, Y=%.3f, Z=%.3f \n", AccelBlock.ax[i], AccelBlock.ay[i], AccelBlock.az[i]);
        }

        //printf("%.3f %.3f %.3f\n", AccelBlock.ax[n - 1], AccelBlock.ay[n - 1], AccelBlock.az[n - 1]);
        oled_display_faz = AccelBlock.az[n - 1];//将数据的最后一帧的加速度数据赋值给oled用于显示
        // 触发AITask标志位，通知AIask检查数据
        if (AITaskHandle != NULL) {
          osThreadFlagsSet(AITaskHandle, 0x02);
        }
      }
    }
    LED_WHITE(LED_OFF);//任务完成，关闭白色灯
  }
}

// AI任务：负责学习和检测异常状态
void StartAITask(void *argument)
{
  bool learn_done = false;// 学习完成标志位
  static uint32_t last_trigger_tick = 0;// 上次触发时间戳
  static uint8_t  last_triggered_status = 0xFF;// 上次触发状态
  //
  while (1)
  {
    // 等待DataParseTask发送数据
    osThreadFlagsWait(0x02, osFlagsWaitAny, osWaitForever);
    //判断是否学习完成，如果未学习完成则继续学习
    if (!learn_done)
    {
      learn_done = AI_Learn_Step();
    }
    // 如果学习完成，则检测异常状态
    else
    {
      // 检测异常状态 任务开始， 打开蓝灯
      LED_BLUE(LED_ON);
      bool anomaly = false; //定义异常状态标志位
      int similarity = AI_Detect(&anomaly);//开始检查异常状态，返回相似度

      if (similarity >= 0)
      {
        ai_display_state.is_anomaly = anomaly ? 1 : 0;// 更新异常状态显示状态
        ai_display_state.similarity = (uint8_t)similarity;//更新相似度显示状态

        uint32_t now = HAL_GetTick();// 获取当前时间戳
        uint8_t cur_status = ai_display_state.is_anomaly;//获取当前异常状态
        // 如果异常状态发生变化，或者超过15秒未触发，就触发一次向云端发送状态
        if (cur_status != last_triggered_status || (now - last_trigger_tick >= 15000))
        {
          last_trigger_tick = now;
          last_triggered_status = cur_status;
          // 触发ESP8266Task发送状态
          if (ESP8266TaskHandle != NULL) {
            osThreadFlagsSet(ESP8266TaskHandle, 0x01);//触发ESP8266Task标志位
          }
        }
      }
      LED_BLUE(LED_OFF);//任务完成，关闭蓝灯
    }
  }
}

// ESP8266任务：负责向云端发送状态
void StartESP8266Task(void *argument)
{
  while (1)
  {
    osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);//等待AI任务触发标志位
    ESP8266_MQTT_Publish_Status(ai_display_state.is_anomaly,ai_display_state.similarity);//发送状态到云端
    osDelay(2000);//等待2秒，再发送一次状态
  }
}

/* USER CODE END Application */

