#include "LSM6DSO.h"

/* ==================== I2C读写函数 ==================== */

int32_t LSM6DSO_I2C_WriteReg(void *handle, uint8_t reg, const uint8_t *buf, uint16_t len)
{
    HAL_StatusTypeDef sts = HAL_I2C_Mem_Write((I2C_HandleTypeDef *)handle,
        LSM6DSO_I2C_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
        (uint8_t *)buf, len, 100);
    return (sts == HAL_OK) ? 0 : -1;
}

int32_t LSM6DSO_I2C_ReadReg(void *handle, uint8_t reg, uint8_t *buf, uint16_t len)
{
    HAL_StatusTypeDef sts = HAL_I2C_Mem_Read((I2C_HandleTypeDef *)handle,
        LSM6DSO_I2C_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
        buf, len, 100);
    return (sts == HAL_OK) ? 0 : -1;
}

/* ==================== 数据解析函数 ==================== */

void LSM6DSO_ParseAccelFrame(const uint8_t buf[7], int16_t *ax, int16_t *ay, int16_t *az)
{
    *ax = (int16_t)(buf[2] << 8 | buf[1]);  /* 跳过 buf[0]=TAG */
    *ay = (int16_t)(buf[4] << 8 | buf[3]);
    *az = (int16_t)(buf[6] << 8 | buf[5]);
}

/* ==================== 传感器初始化 ==================== */

int LSM6DSO_Init(LSM6DSO_HandleTypeDef *hlsm)
{
    /* 陀螺仪断电 */
    if (lsm6dsox_gy_data_rate_set(&hlsm->ctx, LSM6DSOX_GY_ODR_OFF)) return -1;

    /* BDU=1, IF_INC=1 (接口配置最先) */
    if (lsm6dsox_block_data_update_set(&hlsm->ctx, 1)) return -1;
    if (lsm6dsox_auto_increment_set(&hlsm->ctx, 1)) return -1;

    /* TEMP_EN (CTRL4_C bit1) — LSM6DSO 专用 */
    {
        uint8_t tmp = 0x02;
        HAL_I2C_Mem_Write(hlsm->hi2c, LSM6DSO_I2C_ADDR, 0x13,
                          I2C_MEMADD_SIZE_8BIT, &tmp, 1, 100);
    }

    /* High-Performance 模式 — 必须在 ODR 之前设置! (6667Hz 要求 HP=1) */
    if (lsm6dsox_xl_power_mode_set(&hlsm->ctx, LSM6DSOX_HIGH_PERFORMANCE_MD)) return -1;

    /* 加速度计 ODR=6667Hz, FS=±2g */
    if (lsm6dsox_xl_data_rate_set(&hlsm->ctx, LSM6DSOX_XL_ODR_6667Hz)) return -1;
    if (lsm6dsox_xl_full_scale_set(&hlsm->ctx, LSM6DSOX_2g)) return -1;

    /* FIFO: Bypass 清空残留 → 配置 → FIFO mode 启动 */
    lsm6dsox_fifo_mode_set(&hlsm->ctx, LSM6DSOX_BYPASS_MODE);
    if (lsm6dsox_fifo_xl_batch_set(&hlsm->ctx, LSM6DSOX_XL_BATCHED_AT_6667Hz)) return -1;
    if (lsm6dsox_fifo_gy_batch_set(&hlsm->ctx, LSM6DSOX_GY_NOT_BATCHED)) return -1;
    if (lsm6dsox_fifo_temp_batch_set(&hlsm->ctx, LSM6DSOX_TEMP_NOT_BATCHED)) return -1;
    if (lsm6dsox_fifo_timestamp_decimation_set(&hlsm->ctx, LSM6DSOX_NO_DECIMATION)) return -1;
    if (lsm6dsox_fifo_mode_set(&hlsm->ctx, LSM6DSOX_STREAM_MODE )) return -1;
    
    return 0;
}

int LSM6DSO_GetDeviceID(LSM6DSO_HandleTypeDef *hlsm, uint8_t *whoami)
{
    return lsm6dsox_device_id_get(&hlsm->ctx, whoami);
}

int LSM6DSO_GetFIFOLevel(LSM6DSO_HandleTypeDef *hlsm, uint16_t *depth)
{
    return lsm6dsox_fifo_data_level_get(&hlsm->ctx, depth);
}

/* ==================== DMA相关函数 ==================== */

HAL_StatusTypeDef LSM6DSO_StartFIFODMARead(LSM6DSO_HandleTypeDef *hlsm, uint16_t frame_count)
{
    return HAL_I2C_Mem_Read_DMA(hlsm->hi2c, LSM6DSO_I2C_ADDR, 
                                LSM6DSO_FIFO_DATA_OUT_REG, 
                                I2C_MEMADD_SIZE_8BIT,
                                hlsm->fifo_write_ptr, 
                                frame_count * FIFO_FRAME_SIZE);
}

void LSM6DSO_DMARxCpltCallback(LSM6DSO_HandleTypeDef *hlsm)
{
    hlsm->dma_busy = 0;
    
    /* 交换双缓冲指针 */
    uint8_t *tmp = hlsm->fifo_write_ptr;
    hlsm->fifo_write_ptr = hlsm->fifo_read_ptr;
    hlsm->fifo_read_ptr = tmp;
    
    hlsm->fifo_frame_cnt = hlsm->pending_depth;
    hlsm->fifo_ready = 1;
}

void LSM6DSO_I2CErrorCallback(LSM6DSO_HandleTypeDef *hlsm)
{
    hlsm->dma_busy = 0;
    hlsm->err_count++;
}

  /* ===== 使用官方 API 读取 FIFO 并输出最后 10 组加速度数据 ===== */
  /*
  printf("\r\n=== Read last 10 FIFO acceleration samples ===\r\n");
  HAL_Delay(500);  //等待 FIFO 积累数据

  uint16_t fifo_depth = 0;
  if (lsm6dsox_fifo_data_level_get(&lsm6dsox_ctx, &fifo_depth) == 0) {
    // DIFF_FIFO counts 16-bit words; each accel sample = 3 words (X,Y,Z)
    uint16_t total_frames = fifo_depth / 3;
    printf("FIFO depth: %d words, %d frames (%d bytes)\r\n",
           fifo_depth, total_frames, total_frames * FIFO_FRAME_SIZE);

    if (total_frames > 0) {
      // 读全部帧, 输出后 10 组 (传感器已稳定)
      uint8_t *buf = (uint8_t *)malloc(total_frames * FIFO_FRAME_SIZE);
      if (buf == NULL) {
        printf("malloc FAILED!\r\n");
      } else if (HAL_I2C_Mem_Read(&hi2c1, LSM6DSO_I2C_ADDR,
                           LSM6DSO_FIFO_DATA_OUT_REG,
                           I2C_MEMADD_SIZE_8BIT,
                           buf, total_frames * FIFO_FRAME_SIZE, 100) == HAL_OK)
      {
        uint16_t start = (total_frames > 10) ? (total_frames - 10) : 0;
        printf("Showing frames [%d..%d] of %d:\r\n", start + 1, total_frames, total_frames);
        for (uint16_t i = start; i < total_frames; i++) {
          int16_t ax, ay, az;
          parse_accel_frame(&buf[i * FIFO_FRAME_SIZE], &ax, &ay, &az);
          float fax = ax * XL_SENS_2G / 1000.0f * 9.80665f;
          float fay = ay * XL_SENS_2G / 1000.0f * 9.80665f;
          float faz = az * XL_SENS_2G / 1000.0f * 9.80665f;
          printf("  [%2d] X=% 8.3f Y=% 8.3f Z=% 8.3f m/s2\r\n",
                 i + 1, fax, fay, faz);
        }
      } else {
        printf("FIFO read FAILED!\r\n");
      }

      free(buf);

    } else {
      printf("FIFO is empty, no data to read.\r\n");
    }
  } else {
    printf("FIFO depth read FAILED!\r\n");
  }
  printf("=== FIFO read complete ===\r\n\r\n");
  */