#include "Com_debug.h"


void Debug_Init(void)
{
    /* USART2 初始化已经在 MX_USART2_UART_Init() 中完成 */
    /* 如果需要，可以在这里添加其他初始化代码 */
    // MX_USART2_UART_Init();
}


int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, 0xFFFF);
    return ch;
}

