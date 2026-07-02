
#ifndef __LSM6DSO_H__
#define __LSM6DSO_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "lsm6dsox_reg.h"
#include <stdint.h>

/* ==================== 宏定义 ==================== */
#define LSM6DSO_I2C_ADDR          0xD4U   /* SA0=GND: (0x6A<<1) */
#define LSM6DSO_FIFO_DATA_OUT_REG 0x78U   /* LSM6DSOX FIFO TAG (addr wraps 0x78-0x7E) */
#define FIFO_FRAME_SIZE            7       /* TAG + X_L/H, Y_L/H, Z_L/H */
#define FIFO_MAX_FRAMES            438     /* 3072 / 7 */
#define FIFO_MODE_FIFO_VAL         0x01    /* FIFO_CTRL4[2:0] = 001 */

#define XL_SENS_2G      0.061f            /* mg/LSB */
#define G_SENS_500DPS   17.50f            /* mdps/LSB */
#define DEG_TO_RAD      0.0174533f

/* ==================== 类型定义 ==================== */
typedef struct {
    stmdev_ctx_t ctx;              /* 官方驱动上下文 */
    I2C_HandleTypeDef *hi2c;       /* I2C句柄 */
    
    /* FIFO双缓冲DMA相关 */
    uint8_t *fifo_write_ptr;
    uint8_t *fifo_read_ptr;
    volatile uint16_t fifo_frame_cnt;
    volatile uint8_t fifo_ready;
    volatile uint8_t dma_busy;
    volatile uint32_t ovf_count;
    volatile uint32_t err_count;
    volatile uint16_t pending_depth;
} LSM6DSO_HandleTypeDef;

/* 加速度全量数据块：列向量布局，供算法任务消费 */
typedef struct {
    float ax[FIFO_MAX_FRAMES];
    float ay[FIFO_MAX_FRAMES];
    float az[FIFO_MAX_FRAMES];
    uint16_t frame_count;
} AccelDataBlock_t;

/* ==================== 函数声明 ==================== */

/**
 * @brief  I2C写寄存器函数
 * @param  handle: I2C句柄指针
 * @param  reg: 寄存器地址
 * @param  buf: 数据缓冲区
 * @param  len: 数据长度
 * @retval 0: 成功, -1: 失败
 */
int32_t LSM6DSO_I2C_WriteReg(void *handle, uint8_t reg, const uint8_t *buf, uint16_t len);

/**
 * @brief  I2C读寄存器函数
 * @param  handle: I2C句柄指针
 * @param  reg: 寄存器地址
 * @param  buf: 数据缓冲区
 * @param  len: 数据长度
 * @retval 0: 成功, -1: 失败
 */
int32_t LSM6DSO_I2C_ReadReg(void *handle, uint8_t reg, uint8_t *buf, uint16_t len);

/**
 * @brief  从7字节FIFO帧解析加速度数据
 * @param  buf: FIFO数据帧(7字节)
 * @param  ax: X轴加速度原始值输出
 * @param  ay: Y轴加速度原始值输出
 * @param  az: Z轴加速度原始值输出
 * @retval None
 */
void LSM6DSO_ParseAccelFrame(const uint8_t buf[7], int16_t *ax, int16_t *ay, int16_t *az);

/**
 * @brief  初始化LSM6DSO传感器
 * @param  hlsm: LSM6DSO句柄指针
 * @retval 0: 成功, -1: 失败
 */
int LSM6DSO_Init(LSM6DSO_HandleTypeDef *hlsm);

/**
 * @brief  获取LSM6DSO器件ID
 * @param  hlsm: LSM6DSO句柄指针
 * @param  whoami: 器件ID输出
 * @retval 0: 成功, -1: 失败
 */
int LSM6DSO_GetDeviceID(LSM6DSO_HandleTypeDef *hlsm, uint8_t *whoami);

/**
 * @brief  获取FIFO数据深度
 * @param  hlsm: LSM6DSO句柄指针
 * @param  depth: FIFO深度输出(16-bit word数量)
 * @retval 0: 成功, -1: 失败
 */
int LSM6DSO_GetFIFOLevel(LSM6DSO_HandleTypeDef *hlsm, uint16_t *depth);

/**
 * @brief  启动DMA读取FIFO数据
 * @param  hlsm: LSM6DSO句柄指针
 * @param  frame_count: 要读取的帧数
 * @retval HAL状态
 */
HAL_StatusTypeDef LSM6DSO_StartFIFODMARead(LSM6DSO_HandleTypeDef *hlsm, uint16_t frame_count);

/**
 * @brief  DMA读取完成回调函数
 * @param  hlsm: LSM6DSO句柄指针
 * @retval None
 */
void LSM6DSO_DMARxCpltCallback(LSM6DSO_HandleTypeDef *hlsm);

/**
 * @brief  I2C错误回调函数
 * @param  hlsm: LSM6DSO句柄指针
 * @retval None
 */
void LSM6DSO_I2CErrorCallback(LSM6DSO_HandleTypeDef *hlsm);

#ifdef __cplusplus
}
#endif

#endif /* __LSM6DSO_H__ */
