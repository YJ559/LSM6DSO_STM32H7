#include "OLED.h"
#include "ssd1306.h"
#include <stdio.h>
#include <string.h>

/* ==================== 全局变量 ==================== */
static OLED_DispHandleTypeDef *global_oled_handle = NULL;

/* ==================== 函数实现 ==================== */

void OLED_DispInit(OLED_DispHandleTypeDef *holed, I2C_HandleTypeDef *hi2c)
{
    holed->hi2c = hi2c;
    holed->is_initialized = 1;
    global_oled_handle = holed;
    
    /* 调用底层SSD1306初始化 */
    OLED_Init(*hi2c);
}

void OLED_DispClear(OLED_DispHandleTypeDef *holed)
{
    if (!holed->is_initialized) return;
    OLED_Fill(0x00);
}

void OLED_DispRefresh(OLED_DispHandleTypeDef *holed)
{
    if (!holed->is_initialized) return;
    OLED_Refresh();
}

void OLED_DispDrawChar(OLED_DispHandleTypeDef *holed, uint8_t x, uint8_t y, char ch)
{
    if (!holed->is_initialized) return;
    OLED_DrawChar(x, y, (uint8_t)ch);
}

void OLED_DispDrawString(OLED_DispHandleTypeDef *holed, uint8_t x, uint8_t y, const char *str)
{
    if (!holed->is_initialized) return;
    OLED_DrawStr(x, y, (uint8_t *)str);
}

uint8_t OLED_DispDrawStringCentered(OLED_DispHandleTypeDef *holed, uint8_t y, const char *str)
{
    if (!holed->is_initialized) return 0;
    
    uint8_t str_len = strlen(str);
    uint8_t x = (OLED_DISP_WIDTH - str_len * OLED_DISP_CHAR_WIDTH) / 2;
    
    /* 确保x不小于0 */
    if (x > OLED_DISP_WIDTH) x = 0;
    
    OLED_DispDrawString(holed, x, y, str);
    return x;
}

void OLED_DispDisplayAccel(OLED_DispHandleTypeDef *holed, const char *title, float accel_value)
{
    if (!holed->is_initialized) return;
    
    char accel_buf[32];
    
    /* 清屏 */
    //OLED_DispClear(holed);
    
    /* 居中显示标题 */
    OLED_DispDrawStringCentered(holed, 1, title);
    
    /* 格式化加速度值 */
    snprintf(accel_buf, sizeof(accel_buf), "Z-ACC:%.2f", accel_value);
    
    /* 居中显示加速度值 */
    OLED_DispDrawStringCentered(holed, 14, accel_buf);
    
    /* 刷新显示 */
    OLED_DispRefresh(holed);
}

void OLED_DispDisplayLearning(OLED_DispHandleTypeDef *holed, uint16_t learn_count)
{
    if (!holed->is_initialized) return;

    char buf[32];

    OLED_DispDrawStringCentered(holed, 0, "LSM6DSO AI");

    snprintf(buf, sizeof(buf), "AI Learning...");
    OLED_DispDrawStringCentered(holed, 20, buf);

    snprintf(buf, sizeof(buf), "Count: %d", learn_count);
    OLED_DispDrawStringCentered(holed, 36, buf);

    OLED_DispRefresh(holed);

    OLED_DispClear(holed);

}

void OLED_DispDisplayAI(OLED_DispHandleTypeDef *holed, uint8_t is_anomaly, uint8_t similarity, float accel_value)
{
    if (!holed->is_initialized) return;

    char buf[32];

    //

    OLED_DispDrawStringCentered(holed, 0, "LSM6DSO AI");

    snprintf(buf, sizeof(buf), "State: %s", is_anomaly ? "ANOMAL" : "NORMAL");
    OLED_DispDrawString(holed, 0, 16, buf);

    snprintf(buf, sizeof(buf), "Similar: %d%%", similarity);
    OLED_DispDrawString(holed, 0, 32, buf);

    snprintf(buf, sizeof(buf), "Z-ACC: %.2fm/s2", accel_value);
    OLED_DispDrawString(holed, 0, 48, buf);

    OLED_DispRefresh(holed);


}
