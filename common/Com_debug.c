#include "Com_debug.h"

// 重新定义一个函数 => fputc
//int fputc(int ch, FILE *f)
//{
//    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 1000);

 //   return ch;
//}

// 引入 STM32CubeIDE 自动生成的串口句柄声明
extern UART_HandleTypeDef huart1;

/**
  * @brief  重写 GCC 编译器底层标准库的 _write 函数
  * @note   printf 最终会调用此函数进行字符输出
  */
int _write(int file, char *ptr, int len)
{
    // 使用 HAL 库的阻塞模式直接发送数据，超时时间设为 1000ms
    // 如果你使用的是 huart1，这里保持 &huart1；如果是其他串口请对应修改
    HAL_UART_Transmit(&huart1, (uint8_t *)ptr, len, 1000);

    return len;
}
