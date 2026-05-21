#ifndef __COM_DEBUG_H__
#define __COM_DEBUG_H__

#include "usart.h"
#include "stdio.h"
#include "stdarg.h"
#include "string.h"


/* 开发调试项目 => 需要使用大量的printf打印信息 */
/* 项目运行时候 => 不再需要打印信息 */
// #define DEBUG_ENABLE

/* 如果定义了 DEBUG_ENABLE 表示开启打印 */
#ifdef DEBUG_ENABLE

#define _FILE_NAME (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)
#define FILE_NAME (strrchr(_FILE_NAME, '\\') ? strrchr(_FILE_NAME, '\\') + 1 : _FILE_NAME)

#define debug_init() Debug_Init()
#define debug_printf(format, ...) printf("[%s:%d]" format, FILE_NAME, __LINE__, ##__VA_ARGS__)
#define debug_printfln(format, ...) printf("[%s:%d]" format "\r\n", FILE_NAME, __LINE__, ##__VA_ARGS__)

/* 没有定义 DEBUG_ENABLE 表示关闭打印 */
#else

#define debug_init()
#define debug_printf(...)
#define debug_printfln(format, ...)
#endif

void Debug_Init(void);

#endif // !__COM_DEBUG_H__


