#include "hal_usb_bulk.h"
#include <string.h>

T_DjiReturnCode HalUsbBulk_Init(T_DjiHalUsbBulkInfo usbBulkInfo, T_DjiUsbBulkHandle *usbBulkHandle)
{
    *usbBulkHandle = (T_DjiUsbBulkHandle)1;
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

T_DjiReturnCode HalUsbBulk_DeInit(T_DjiUsbBulkHandle usbBulkHandle)
{
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

T_DjiReturnCode HalUsbBulk_WriteData(T_DjiUsbBulkHandle usbBulkHandle, const uint8_t *buf, uint32_t len, uint32_t *realLen)
{
    if (realLen) *realLen = 0;
    return DJI_ERROR_SYSTEM_MODULE_CODE_NONSUPPORT;
}

T_DjiReturnCode HalUsbBulk_ReadData(T_DjiUsbBulkHandle usbBulkHandle, uint8_t *buf, uint32_t len, uint32_t *realLen)
{
    if (realLen) *realLen = 0;
    return DJI_ERROR_SYSTEM_MODULE_CODE_NONSUPPORT;
}

T_DjiReturnCode HalUsbBulk_GetDeviceInfo(T_DjiHalUsbBulkDeviceInfo *deviceInfo)
{
    memset(deviceInfo, 0, sizeof(T_DjiHalUsbBulkDeviceInfo));
    deviceInfo->vid = 0x2CA3;
    deviceInfo->pid = 0x001F;
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}
