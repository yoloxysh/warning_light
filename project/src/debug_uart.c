#include "debug_uart.h"
#include "wk_usart.h"
#include "at32f435_437.h"
#include <stdarg.h>
#include <stdio.h>

static char s_printBuf[512];

void DebugUart_Init(void)
{
    wk_uart5_init();
}

void DebugUart_SendByte(uint8_t data)
{
    while (usart_flag_get(UART5, USART_TDBE_FLAG) == RESET);
    usart_data_transmit(UART5, data);
}

void DebugUart_SendString(const char *str)
{
    while (*str) {
        DebugUart_SendByte((uint8_t)*str++);
    }
}

void DebugUart_Printf(const char *fmt, ...)
{
    va_list args;
    int len;
    
    va_start(args, fmt);
    len = vsnprintf(s_printBuf, sizeof(s_printBuf), fmt, args);
    va_end(args);
    
    if (len > 0) {
        DebugUart_SendString(s_printBuf);
    }
}
