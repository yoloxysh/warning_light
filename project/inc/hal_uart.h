#ifndef HAL_UART_H
#define HAL_UART_H

#include "dji_platform.h"

#ifdef __cplusplus
extern "C" {
#endif

T_DjiReturnCode HalUart_Init(E_DjiHalUartNum uartNum, uint32_t baudRate, T_DjiUartHandle *uartHandle);
T_DjiReturnCode HalUart_DeInit(T_DjiUartHandle uartHandle);
T_DjiReturnCode HalUart_WriteData(T_DjiUartHandle uartHandle, const uint8_t *buf, uint32_t len, uint32_t *realLen);
T_DjiReturnCode HalUart_ReadData(T_DjiUartHandle uartHandle, uint8_t *buf, uint32_t len, uint32_t *realLen);
T_DjiReturnCode HalUart_GetStatus(E_DjiHalUartNum uartNum, T_DjiUartStatus *status);
T_DjiReturnCode HalUart_GetDeviceInfo(T_DjiHalUartDeviceInfo *deviceInfo);

void HalUart_RxIrqHandler(void);
void HalUart_GetDebugCounters(uint32_t *rxCnt, uint32_t *txCnt);

/* PSDK UART (USART1 / PA9 / PA10) runtime release / acquire.
 * Release: disable USART1 TX+RX, set PA9/PA10 to floating input (Hi-Z),
 *          so the shared physical UART line can be used by another device
 *          (e.g. DJI Speaker) without bus contention.
 * Acquire: restore PA9/PA10 to alternate function and re-init USART1
 *          with the cached baud rate. */
void HalUart_Release(void);
void HalUart_Acquire(void);

#ifdef __cplusplus
}
#endif

#endif // HAL_UART_H
