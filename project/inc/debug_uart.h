#ifndef __DEBUG_UART_H
#define __DEBUG_UART_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

void DebugUart_Init(void);
void DebugUart_SendByte(uint8_t data);
void DebugUart_SendString(const char *str);
void DebugUart_Printf(const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif
