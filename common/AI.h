#ifndef _AI_H
#define _AI_H

#include "main.h"
#include <stdbool.h>
#include "NanoEdgeAI.h"
#include "LSM6DSO.h"


extern enum neai_state neai_status;
extern uint8_t similarity;
extern float input_signal[NEAI_INPUT_SIGNAL_LENGTH * NEAI_INPUT_AXIS_NUMBER];

extern AccelDataBlock_t AccelBlock;

void AI_Init(bool is_learning);


/* 引用 freertos.c 中的全量加速度数据块 */

// 1. 初始化 NanoEdge AI 异常检测模型（false 表示从头开始现场学习）

// 2. 在线学习阶段

// 模型需要足够的正常样本来建立基准。这里让它连续学习 200 次正常振动

//void AI_Learn(void);
//void AI_ Start (void);


bool AI_Learn_Step(void);
bool AI_Is_Learning_Done(void);
uint16_t AI_Get_Learn_Count(void);
int  AI_Detect(bool *anomaly);

#endif


