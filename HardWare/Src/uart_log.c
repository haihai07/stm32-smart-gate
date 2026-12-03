#include "uart_log.h"
#include "usart.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

//使用串口1格式化打印字符串
void Uart1_Printf(char *fmt, ...)
{
    static char buffer[50];

    va_list arg;

    va_start(arg, fmt);
    vsnprintf((char *)buffer, sizeof(buffer), fmt, arg);
    va_end(arg);

    HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
}

