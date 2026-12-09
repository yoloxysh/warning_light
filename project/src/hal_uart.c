#include "hal_uart.h"
#include "osal.h"
#include "at32f435_437.h"
#include "FreeRTOS.h"
#include "task.h"
#include "debug_uart.h"
#include <string.h>
#include <stdbool.h>

/* ---------- Ring Buffer (from DJI official demo) ---------- */
#define RINGBUF_MIN(a, b) (((a)<(b))?(a):(b))

typedef struct {
    uint8_t  *bufferPtr;
    uint16_t  bufferSize;
    uint16_t  readIndex;
    uint16_t  writeIndex;
} T_RingBuffer;

static uint16_t RingBuf_CutBufSizeToPowOfTwo(uint16_t bufSize)
{
    uint16_t i = 0;
    while ((1 << (++i)) <= bufSize);
    return (uint16_t)(1 << (--i));
}

static void RingBuf_Init(T_RingBuffer *p, uint8_t *buf, uint16_t size)
{
    p->readIndex  = 0;
    p->writeIndex = 0;
    p->bufferPtr  = buf;
    p->bufferSize = RingBuf_CutBufSizeToPowOfTwo(size);
}

static uint16_t RingBuf_Put(T_RingBuffer *p, const uint8_t *data, uint16_t len)
{
    uint16_t writeUpLen;
    len = RINGBUF_MIN(len, (uint16_t)(p->bufferSize - p->writeIndex + p->readIndex));
    writeUpLen = RINGBUF_MIN(len, (uint16_t)(p->bufferSize - (p->writeIndex & (p->bufferSize - 1))));
    memcpy(p->bufferPtr + (p->writeIndex & (p->bufferSize - 1)), data, writeUpLen);
    memcpy(p->bufferPtr, data + writeUpLen, len - writeUpLen);
    p->writeIndex += len;
    return len;
}

static uint16_t RingBuf_Get(T_RingBuffer *p, uint8_t *data, uint16_t len)
{
    uint16_t readUpLen;
    len = RINGBUF_MIN(len, (uint16_t)(p->writeIndex - p->readIndex));
    readUpLen = RINGBUF_MIN(len, (uint16_t)(p->bufferSize - (p->readIndex & (p->bufferSize - 1))));
    memcpy(data, p->bufferPtr + (p->readIndex & (p->bufferSize - 1)), readUpLen);
    memcpy(data + readUpLen, p->bufferPtr, len - readUpLen);
    p->readIndex += len;
    return len;
}

static uint16_t RingBuf_GetUnusedSize(T_RingBuffer *p)
{
    return (uint16_t)(p->bufferSize - p->writeIndex + p->readIndex);
}
/* ---------------------------------------------------------- */

#define UART1_RX_BUF_SIZE    8192
#define UART1_TX_BUF_SIZE    4096

#define HAL_UART_USB_UART_FT232_VID  (0x067B)
#define HAL_UART_USB_UART_FT232_PID  (0x2303)

static T_RingBuffer s_uart1RxRingBuf;
static T_RingBuffer s_uart1TxRingBuf;
static uint8_t s_uart1RxBuf[UART1_RX_BUF_SIZE];
static uint8_t s_uart1TxBuf[UART1_TX_BUF_SIZE];

static T_DjiMutexHandle s_uart1Mutex;
static uint32_t s_uart1BaudRate = 921600;
static bool s_uart1Released = false;

typedef struct {
    uint8_t uartNum;
} T_UartHandleStruct;

static void HalUart_UsartInit(uint32_t baudRate)
{
    gpio_init_type gpio_init_struct;

    s_uart1BaudRate = baudRate;

    crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
    crm_periph_clock_enable(CRM_USART1_PERIPH_CLOCK, TRUE);

    /* PA9 TX */
    gpio_default_para_init(&gpio_init_struct);
    gpio_pin_mux_config(GPIOA, GPIO_PINS_SOURCE9, GPIO_MUX_7);
    gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_MODERATE;
    gpio_init_struct.gpio_out_type       = GPIO_OUTPUT_PUSH_PULL;
    gpio_init_struct.gpio_mode           = GPIO_MODE_MUX;
    gpio_init_struct.gpio_pins           = GPIO_PINS_9;
    gpio_init_struct.gpio_pull           = GPIO_PULL_NONE;
    gpio_init(GPIOA, &gpio_init_struct);

    /* PA10 RX */
    gpio_pin_mux_config(GPIOA, GPIO_PINS_SOURCE10, GPIO_MUX_7);
    gpio_init_struct.gpio_pins = GPIO_PINS_10;
    gpio_init_struct.gpio_pull = GPIO_PULL_UP;
    gpio_init(GPIOA, &gpio_init_struct);

    usart_init(USART1, baudRate, USART_DATA_8BITS, USART_STOP_1_BIT);
    usart_parity_selection_config(USART1, USART_PARITY_NONE);
    usart_hardware_flow_control_set(USART1, USART_HARDWARE_FLOW_NONE);
    usart_transmitter_enable(USART1, TRUE);
    usart_receiver_enable(USART1, TRUE);

    usart_interrupt_enable(USART1, USART_RDBF_INT, TRUE);
    /* TXE interrupt enabled on demand in WriteData */

    nvic_irq_enable(USART1_IRQn, 5, 0);

    usart_enable(USART1, TRUE);

    s_uart1Released = false;

    DebugUart_Printf("[UART] Init OK uartNum=0 baudRate=%u\r\n", baudRate);
}

T_DjiReturnCode HalUart_Init(E_DjiHalUartNum uartNum, uint32_t baudRate, T_DjiUartHandle *uartHandle)
{
    T_UartHandleStruct *h;

    h = pvPortMalloc(sizeof(T_UartHandleStruct));
    if (h == NULL) {
        return DJI_ERROR_SYSTEM_MODULE_CODE_MEMORY_ALLOC_FAILED;
    }

    if (uartNum == DJI_HAL_UART_NUM_0) {
        RingBuf_Init(&s_uart1RxRingBuf, s_uart1RxBuf, UART1_RX_BUF_SIZE);
        RingBuf_Init(&s_uart1TxRingBuf, s_uart1TxBuf, UART1_TX_BUF_SIZE);
        Osal_MutexCreate(&s_uart1Mutex);
        HalUart_UsartInit(baudRate);
        h->uartNum = 0;
    } else {
        h->uartNum = 1;
    }

    *uartHandle = h;
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

T_DjiReturnCode HalUart_DeInit(T_DjiUartHandle uartHandle)
{
    if (uartHandle != NULL) {
        vPortFree(uartHandle);
    }
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

T_DjiReturnCode HalUart_WriteData(T_DjiUartHandle uartHandle, const uint8_t *buf, uint32_t len, uint32_t *realLen)
{
    uint16_t written;

    (void)uartHandle;

    Osal_MutexLock(s_uart1Mutex);
    written = RingBuf_Put(&s_uart1TxRingBuf, buf, (uint16_t)len);
    usart_interrupt_enable(USART1, USART_TDBE_INT, TRUE);
    Osal_MutexUnlock(s_uart1Mutex);

    if (realLen != NULL) {
        *realLen = written;
    }
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

T_DjiReturnCode HalUart_ReadData(T_DjiUartHandle uartHandle, uint8_t *buf, uint32_t len, uint32_t *realLen)
{
    uint16_t read;

    (void)uartHandle;

    Osal_MutexLock(s_uart1Mutex);
    read = RingBuf_Get(&s_uart1RxRingBuf, buf, (uint16_t)len);
    Osal_MutexUnlock(s_uart1Mutex);

    if (realLen != NULL) {
        *realLen = read;
    }
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

T_DjiReturnCode HalUart_GetStatus(E_DjiHalUartNum uartNum, T_DjiUartStatus *status)
{
    if (status == NULL) {
        return DJI_ERROR_SYSTEM_MODULE_CODE_INVALID_PARAMETER;
    }
    status->isConnect = true;
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

T_DjiReturnCode HalUart_GetDeviceInfo(T_DjiHalUartDeviceInfo *deviceInfo)
{
    if (deviceInfo == NULL) {
        return DJI_ERROR_SYSTEM_MODULE_CODE_INVALID_PARAMETER;
    }
    deviceInfo->vid = HAL_UART_USB_UART_FT232_VID;
    deviceInfo->pid = HAL_UART_USB_UART_FT232_PID;
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

void HalUart_GetDebugCounters(uint32_t *rxCnt, uint32_t *txCnt)
{
    if (rxCnt) *rxCnt = 0;
    if (txCnt) *txCnt = 0;
}

/* USART1 IRQ - called from at32f435_437_int.c */
void HalUart_RxIrqHandler(void)
{
    uint8_t data;
    uint16_t realPut;

    if (usart_flag_get(USART1, USART_RDBF_FLAG) != RESET) {
        data = (uint8_t)usart_data_receive(USART1);
        realPut = RingBuf_Put(&s_uart1RxRingBuf, &data, 1);
        (void)realPut;
    }

    if (usart_flag_get(USART1, USART_TDBE_FLAG) != RESET &&
        usart_interrupt_flag_get(USART1, USART_TDBE_FLAG) != RESET) {
        if (RingBuf_Get(&s_uart1TxRingBuf, &data, 1)) {
            usart_data_transmit(USART1, data);
        } else {
            usart_interrupt_enable(USART1, USART_TDBE_INT, FALSE);
        }
    }

    if (usart_flag_get(USART1, USART_ROERR_FLAG) != RESET) {
        usart_data_receive(USART1);
    }
}

void HalUart_Release(void)
{
    gpio_init_type gpio_init_struct;

    if (s_uart1Released) {
        return;
    }

    nvic_irq_disable(USART1_IRQn);
    usart_interrupt_enable(USART1, USART_RDBF_INT, FALSE);
    usart_interrupt_enable(USART1, USART_TDBE_INT, FALSE);
    usart_transmitter_enable(USART1, FALSE);
    usart_receiver_enable(USART1, FALSE);
    usart_enable(USART1, FALSE);

    /* PA9 / PA10 -> floating input (Hi-Z): release the shared bus */
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_mode  = GPIO_MODE_INPUT;
    gpio_init_struct.gpio_pull  = GPIO_PULL_NONE;
    gpio_init_struct.gpio_pins  = GPIO_PINS_9 | GPIO_PINS_10;
    gpio_init(GPIOA, &gpio_init_struct);

    s_uart1Released = true;

    DebugUart_Printf("[UART] Released: PA9/PA10 -> Hi-Z, USART1 OFF\r\n");
}

void HalUart_Acquire(void)
{
    if (!s_uart1Released) {
        return;
    }

    HalUart_UsartInit(s_uart1BaudRate);

    DebugUart_Printf("[UART] Acquired: USART1 ON @%u\r\n", s_uart1BaudRate);
}
