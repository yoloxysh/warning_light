#include "hal_i2c.h"
#include "soft_i2c.h"
#include "dji_sdk_cc.h"
#include "osal.h"
#include "at32f435_437.h"
#include "FreeRTOS.h"
#include <string.h>

#define I2C_DEVICE_RESET_TIME_MS       50
#define I2C_DEVICE_WAIT_RESET_TIME_MS  100

#define RST_HIGH()  gpio_bits_set(DJI_SDK_CC_RST_PORT, DJI_SDK_CC_RST_PIN)
#define RST_LOW()   gpio_bits_reset(DJI_SDK_CC_RST_PORT, DJI_SDK_CC_RST_PIN)

typedef struct {
    uint32_t speed;
    uint16_t devAddr;
} T_I2cHandleStruct;

T_DjiReturnCode HalI2c_Init(T_DjiHalI2cConfig i2cConfig, T_DjiI2cHandle *i2cHandle)
{
    T_I2cHandleStruct *i2cHandleStruct;

    i2cHandleStruct = pvPortMalloc(sizeof(T_I2cHandleStruct));
    if (i2cHandleStruct == NULL) {
        return DJI_ERROR_SYSTEM_MODULE_CODE_MEMORY_ALLOC_FAILED;
    }

    i2cHandleStruct->speed   = i2cConfig.i2cSpeed;
    i2cHandleStruct->devAddr = i2cConfig.devAddress;

    /* Reset security chip - same as official demo */
    RST_LOW();
    Osal_TaskSleepMs(I2C_DEVICE_RESET_TIME_MS);
    RST_HIGH();
    Osal_TaskSleepMs(I2C_DEVICE_WAIT_RESET_TIME_MS);

    *i2cHandle = i2cHandleStruct;

    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

T_DjiReturnCode HalI2c_DeInit(T_DjiI2cHandle i2cHandle)
{
    if (i2cHandle != NULL) {
        vPortFree(i2cHandle);
    }

    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

T_DjiReturnCode HalI2c_WriteData(T_DjiI2cHandle i2cHandle, uint16_t devAddress, const uint8_t *buf,
                                  uint32_t len, uint32_t *realLen)
{
    uint8_t result;

    (void)i2cHandle;

    if (len == 0) {
        *realLen = 0;
        return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
    }

    result = SoftI2C_WriteRaw((uint8_t)devAddress, buf, (uint16_t)len);

    if (result == SOFT_I2C_OK) {
        *realLen = len;
        return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
    } else {
        *realLen = 0;
        return DJI_ERROR_SYSTEM_MODULE_CODE_UNKNOWN;
    }
}

T_DjiReturnCode HalI2c_ReadData(T_DjiI2cHandle i2cHandle, uint16_t devAddress, uint8_t *buf,
                                 uint32_t len, uint32_t *realLen)
{
    uint8_t result;

    (void)i2cHandle;

    result = SoftI2C_ReadRaw((uint8_t)devAddress, buf, (uint16_t)len);

    if (result == SOFT_I2C_OK) {
        *realLen = len;
        return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
    } else {
        *realLen = 0;
        return DJI_ERROR_SYSTEM_MODULE_CODE_UNKNOWN;
    }
}
