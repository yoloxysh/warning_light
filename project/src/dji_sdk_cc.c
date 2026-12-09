#include "dji_sdk_cc.h"
#include "soft_i2c.h"
#include "at32f435_437.h"
#include "FreeRTOS.h"
#include "task.h"
#include "debug_uart.h"

#define RST_HIGH()      gpio_bits_set(DJI_SDK_CC_RST_PORT, DJI_SDK_CC_RST_PIN)
#define RST_LOW()       gpio_bits_reset(DJI_SDK_CC_RST_PORT, DJI_SDK_CC_RST_PIN)

void DJI_SDK_CC_Init(void)
{
    SoftI2C_Init();
    RST_HIGH();
}

void DJI_SDK_CC_Reset(void)
{
    RST_LOW();
    vTaskDelay(pdMS_TO_TICKS(50));  /* 至少 200us，使用 50ms 确保稳定 */
    
    RST_HIGH();
    vTaskDelay(pdMS_TO_TICKS(100));  /* 等待芯片稳定，增加到 100ms */
}

uint8_t DJI_SDK_CC_IsPresent(void)
{
    uint8_t result;
    result = SoftI2C_IsDeviceReady(DJI_SDK_CC_I2C_ADDR);
    DebugUart_Printf("[CC] IsPresent check addr=0x%02X result=%d\r\n", DJI_SDK_CC_I2C_ADDR, result);
    return result;
}

uint8_t DJI_SDK_CC_Read(uint8_t regAddr, uint8_t *data, uint16_t len)
{
    return SoftI2C_Read(DJI_SDK_CC_I2C_ADDR, regAddr, data, len);
}

uint8_t DJI_SDK_CC_Write(uint8_t regAddr, const uint8_t *data, uint16_t len)
{
    return SoftI2C_Write(DJI_SDK_CC_I2C_ADDR, regAddr, data, len);
}

uint8_t DJI_SDK_CC_GetAuthData(uint8_t *data, uint16_t *len)
{
    if (!DJI_SDK_CC_IsPresent()) {
        return DJI_SDK_CC_ERR_NOT_FOUND;
    }
    
    if (DJI_SDK_CC_Read(0x00, data, 32) != SOFT_I2C_OK) {
        return DJI_SDK_CC_ERR_I2C;
    }
    
    *len = 32;
    return DJI_SDK_CC_OK;
}
