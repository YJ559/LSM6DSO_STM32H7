#ifndef __COM_DEBUG_H__
#define __COM_DEBUG_H__

#include "usart.h"
#include "stdio.h"
#include "stdarg.h"
#include <string.h>
#include "cmsis_os2.h"
// 开启调试打印会占用CPU资源和串口资源 => 通过串口发送数据 打印10字节约需要1ms 严重影响飞控的性能
// 如果需要在飞控上调试需要关闭所有的打印 只保留必要的信息
// 建议一般只在地面调试时开启
#define DEBUG_LOG_ENABLE 1

#ifdef DEBUG_LOG_ENABLE

// 使用预定义的方式 只打印文件名 不打印路径信息
// strrchr()从后向前查找字符串中的字符
#define __FILE_NAME__ (strrchr(__FILE__, '\\') ? strrchr(__FILE__, '\\') + 1 : __FILE__)
#define __FILE_NAME (strrchr(__FILE_NAME__, '/') ? strrchr(__FILE_NAME__, '/') + 1 : __FILE_NAME__)

// 使用预定义的方式实现调试打印 打印前 显示所在的文件和行号
#define debug_printf(format, ...) printf("[%s:%d]  " format, __FILE_NAME, __LINE__, ##__VA_ARGS__)

#else
// 如果未开启调试打印
#define debug_printf(format, ...)
#endif // ifdef


extern osMutexId_t PrintfMutex;

static inline void Safe_Printf(const char *format, ...)
{
    if (PrintfMutex != NULL) {
        osMutexAcquire(PrintfMutex, osWaitForever);
    }
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    if (PrintfMutex != NULL) {
        osMutexRelease(PrintfMutex);
    }
}

#endif //
