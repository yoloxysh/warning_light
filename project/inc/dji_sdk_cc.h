#ifndef __DJI_SDK_CC_H
#define __DJI_SDK_CC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* DJI SDK CC I2C address (7-bit) */
#define DJI_SDK_CC_I2C_ADDR     0x2A

/* Reset pin definition */
#define DJI_SDK_CC_RST_PIN      GPIO_PINS_15
#define DJI_SDK_CC_RST_PORT     GPIOC

/* Return codes */
#define DJI_SDK_CC_OK           0
#define DJI_SDK_CC_ERR_I2C      1
#define DJI_SDK_CC_ERR_NOT_FOUND 2

/* Initialization */
void DJI_SDK_CC_Init(void);

/* Reset chip (active low) */
void DJI_SDK_CC_Reset(void);

/* Check if chip is present */
uint8_t DJI_SDK_CC_IsPresent(void);

/* Read data from chip */
uint8_t DJI_SDK_CC_Read(uint8_t regAddr, uint8_t *data, uint16_t len);

/* Write data to chip */
uint8_t DJI_SDK_CC_Write(uint8_t regAddr, const uint8_t *data, uint16_t len);

/* Get authentication data (for PSDK) */
uint8_t DJI_SDK_CC_GetAuthData(uint8_t *data, uint16_t *len);

#ifdef __cplusplus
}
#endif

#endif /* __DJI_SDK_CC_H */
