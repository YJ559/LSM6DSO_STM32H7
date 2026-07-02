
#ifndef __OLED_H
#define __OLED_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

/* ==================== 宏定义 ==================== */
#define OLED_DISP_WIDTH  128  /* OLED宽度128像素 */
#define OLED_DISP_HEIGHT  64  /* OLED高度64像素 */
#define OLED_DISP_CHAR_WIDTH  6  /* 字符宽度 */
#define OLED_DISP_CHAR_HEIGHT  8  /* 字符高度 */

/* ==================== 类型定义 ==================== */
typedef struct {
    I2C_HandleTypeDef *hi2c;  /* I2C句柄 */
    uint8_t is_initialized;   /* 初始化标志 */
} OLED_DispHandleTypeDef;

/* ==================== 函数声明 ==================== */

/**
 * @brief  OLED初始化
 * @param  holed: OLED句柄指针
 * @param  hi2c: I2C句柄指针
 * @retval None
 */
void OLED_DispInit(OLED_DispHandleTypeDef *holed, I2C_HandleTypeDef *hi2c);

/**
 * @brief  OLED清屏
 * @param  holed: OLED句柄指针
 * @retval None
 */
void OLED_DispClear(OLED_DispHandleTypeDef *holed);

/**
 * @brief  OLED刷新显示
 * @param  holed: OLED句柄指针
 * @retval None
 */
void OLED_DispRefresh(OLED_DispHandleTypeDef *holed);

/**
 * @brief  在指定位置绘制字符
 * @param  holed: OLED句柄指针
 * @param  x: 横坐标
 * @param  y: 纵坐标
 * @param  ch: 要绘制的字符
 * @retval None
 */
void OLED_DispDrawChar(OLED_DispHandleTypeDef *holed, uint8_t x, uint8_t y, char ch);

/**
 * @brief  在指定位置绘制字符串
 * @param  holed: OLED句柄指针
 * @param  x: 横坐标
 * @param  y: 纵坐标
 * @param  str: 要绘制的字符串
 * @retval None
 */
void OLED_DispDrawString(OLED_DispHandleTypeDef *holed, uint8_t x, uint8_t y, const char *str);

/**
 * @brief  在指定位置居中绘制字符串
 * @param  holed: OLED句柄指针
 * @param  y: 纵坐标
 * @param  str: 要绘制的字符串
 * @retval 实际绘制的x坐标
 */
uint8_t OLED_DispDrawStringCentered(OLED_DispHandleTypeDef *holed, uint8_t y, const char *str);

/**
 * @brief  显示标题和加速度值
 * @param  holed: OLED句柄指针
 * @param  title: 标题字符串
 * @param  accel_value: 加速度值
 * @retval None
 */
void OLED_DispDisplayAccel(OLED_DispHandleTypeDef *holed, const char *title, float accel_value);

/**
 * @brief  显示AI诊断结果和加速度
 * @param  holed: OLED句柄指针
 * @param  is_anomaly: 是否异常（0=正常，1=异常）
 * @param  similarity: 相似度（0-100）
 * @param  accel_value: 加速度值
 * @retval None
 */
void OLED_DispDisplayAI(OLED_DispHandleTypeDef *holed, uint8_t is_anomaly, uint8_t similarity, float accel_value);

void OLED_DispDisplayLearning(OLED_DispHandleTypeDef *holed, uint16_t learn_count);

#ifdef __cplusplus
}
#endif

#endif /* __OLED_H__ */
