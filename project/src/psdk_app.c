#pragma anon_unions
#include "psdk_app.h"
#include "osal.h"
#include "hal_uart.h"
#include "hal_i2c.h"
#include "hal_usb_bulk.h"
#include "dji_sdk_app_info.h"
#include "widget_file_binary_array.h"
#include "rgb_led.h" 
#include "dji_sdk_cc.h"
#include "debug_uart.h"

#include "dji_platform.h"
#include "dji_core.h"
#include "dji_widget.h"
#include "dji_logger.h"
#include "dji_aircraft_info.h"

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "at32f435_437.h"
#include <string.h>
#include <stdio.h>
#include "wk_gpio.h"

/* Widget index definition */
#define WIDGET_INDEX_SWITCH     0
#define WIDGET_INDEX_MODE       1
#define WIDGET_INDEX_BRIGHTNESS 2
#define WIDGET_INDEX_COLOR      3
#define WIDGET_INDEX_UART   		4
#define WIDGET_INDEX_POWER  		5
#define WIDGET_COUNT        		6

// 保存的状态结构体（4 字节对齐，总大小 32 字节）
#pragma pack(push, 4)
typedef struct {
    uint32_t magic;          // 魔数 0x5A5A5A5A
    uint16_t checksum;       // 简单累加和校验
    uint16_t reserved;       // 填充字节，保持 4 字节对齐
    int32_t lightSwitch;     // 0/1
    int32_t lightMode;       // 0~4
    int32_t brightness;      // 0~100
    int32_t colorIndex;      // 0~7
    int32_t uartState;       // PC14
    int32_t powerState;      // PC13
} AppState_t;
#pragma pack(pop)
// Flash 存储地址（AT32F435CGT7 1MB Flash，使用 Bank2 最后一个扇区起始地址）
#define APP_STATE_FLASH_ADDR   0x080FF800   // 确保此地址不在代码区内

static AppState_t g_appState;   // 运行时状态缓存

/* ===== Speaker ===== */
#define SPEAKER_AUDIO_BUF_SIZE  (64 * 1024)

static T_DjiWidgetSpeakerState s_speakerState;

static void Speaker_InitState(void)
{
    s_speakerState.state    = DJI_WIDGET_SPEAKER_STATE_IDEL;
    s_speakerState.workMode = DJI_WIDGET_SPEAKER_WORK_MODE_VOICE;
    s_speakerState.playMode = DJI_WIDGET_SPEAKER_PLAY_MODE_SINGLE_PLAY;
    s_speakerState.volume   = 60;
}
static uint8_t  s_audioBuf[SPEAKER_AUDIO_BUF_SIZE];
static uint32_t s_audioBufLen = 0;

static T_DjiReturnCode Speaker_GetState(T_DjiWidgetSpeakerState *state)
{
    *state = s_speakerState;
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

static T_DjiReturnCode Speaker_SetWorkMode(E_DjiWidgetSpeakerWorkMode workMode)
{
    s_speakerState.workMode = workMode;
    DebugUart_Printf("[SPEAKER] WorkMode=%d\r\n", workMode);
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

static T_DjiReturnCode Speaker_SetPlayMode(E_DjiWidgetSpeakerPlayMode playMode)
{
    s_speakerState.playMode = playMode;
    DebugUart_Printf("[SPEAKER] PlayMode=%d\r\n", playMode);
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

static T_DjiReturnCode Speaker_SetVolume(uint8_t volume)
{
    s_speakerState.volume = volume;
    DebugUart_Printf("[SPEAKER] Volume=%d\r\n", volume);
    /* TODO: 写你的喊话器硬件音量控制代码 */
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

static T_DjiReturnCode Speaker_StartPlay(void)
{
    s_speakerState.state = DJI_WIDGET_SPEAKER_STATE_PLAYING;
    DebugUart_Printf("[SPEAKER] StartPlay, len=%u bytes\r\n", s_audioBufLen);
    /* TODO: 触发喊话器硬件播放 s_audioBuf（PCM/MP3 数据） */
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

static T_DjiReturnCode Speaker_StopPlay(void)
{
    s_speakerState.state = DJI_WIDGET_SPEAKER_STATE_IDEL;
    DebugUart_Printf("[SPEAKER] StopPlay\r\n");
    /* TODO: 停止硬件播放 */
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

static T_DjiReturnCode Speaker_ReceiveTtsData(E_DjiWidgetTransmitDataEvent event,
                                               uint32_t offset, uint8_t *buf, uint16_t size)
{
    switch (event) {
    case DJI_WIDGET_TRANSMIT_DATA_EVENT_START:
        s_audioBufLen = 0;
        s_speakerState.state = DJI_WIDGET_SPEAKER_STATE_TRANSMITTING;
        DebugUart_Printf("[SPEAKER] TTS transfer start\r\n");
        break;
    case DJI_WIDGET_TRANSMIT_DATA_EVENT_TRANSMIT:
        if (offset + size <= SPEAKER_AUDIO_BUF_SIZE) {
            memcpy(s_audioBuf + offset, buf, size);
            s_audioBufLen = offset + size;
        }
        break;
    case DJI_WIDGET_TRANSMIT_DATA_EVENT_FINISH:
        s_speakerState.state = DJI_WIDGET_SPEAKER_STATE_IN_TTS_CONVERSION;
        DebugUart_Printf("[SPEAKER] TTS transfer done, total=%u\r\n", s_audioBufLen);
        /* TODO: 触发 TTS 转换或直接播放 */
        break;
    case DJI_WIDGET_TRANSMIT_DATA_EVENT_ABORT:
        s_speakerState.state = DJI_WIDGET_SPEAKER_STATE_IDEL;
        break;
    }
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

static T_DjiReturnCode Speaker_ReceiveVoiceData(E_DjiWidgetTransmitDataEvent event,
                                                 uint32_t offset, uint8_t *buf, uint16_t size)
{
    switch (event) {
    case DJI_WIDGET_TRANSMIT_DATA_EVENT_START:
        s_audioBufLen = 0;
        s_speakerState.state = DJI_WIDGET_SPEAKER_STATE_TRANSMITTING;
        DebugUart_Printf("[SPEAKER] Voice transfer start\r\n");
        break;
    case DJI_WIDGET_TRANSMIT_DATA_EVENT_TRANSMIT:
        if (offset + size <= SPEAKER_AUDIO_BUF_SIZE) {
            memcpy(s_audioBuf + offset, buf, size);
            s_audioBufLen = offset + size;
        }
        break;
    case DJI_WIDGET_TRANSMIT_DATA_EVENT_FINISH:
        s_speakerState.state = DJI_WIDGET_SPEAKER_STATE_IDEL;
        DebugUart_Printf("[SPEAKER] Voice transfer done, total=%u\r\n", s_audioBufLen);
        /* TODO: 触发硬件播放 s_audioBuf */
        break;
    case DJI_WIDGET_TRANSMIT_DATA_EVENT_ABORT:
        s_speakerState.state = DJI_WIDGET_SPEAKER_STATE_IDEL;
        break;
    }
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

/* Widget state */
static volatile int32_t g_lightSwitch = 0;
static volatile int32_t g_lightMode = 0;
static volatile int32_t g_brightness = 100;
static volatile int32_t g_colorIndex = 0;
static int32_t s_widgetValueList[WIDGET_COUNT] = {0, 0, 100, 0 ,0};

/* Mutex for thread safety */
static SemaphoreHandle_t s_widgetMutex = NULL;

/* Predefined colors */
static const rgb_color_t s_colorPresets[] = {
    {255, 0,   0  },
    {0,   255, 0  },
    {0,   0,   255},
    {255, 255, 0  },
    {255, 0,   255},
    {0,   255, 255},
    {255, 255, 255},
    {255, 165, 0  },
};
#define COLOR_PRESET_COUNT  (sizeof(s_colorPresets) / sizeof(rgb_color_t))

// 计算校验和（跳过 checksum 字段）
static uint16_t AppState_CalcChecksum(const AppState_t *state) {
    uint32_t sum = 0;
    const uint8_t *p = (const uint8_t *)state;
    for (size_t i = 0; i < sizeof(AppState_t); i++) {
        // 跳过 checksum 和 reserved 字段（偏移 4 到 7 字节）
        if (i >= offsetof(AppState_t, checksum) && i < offsetof(AppState_t, lightSwitch))
            continue;
        sum += p[i];
    }
    return (uint16_t)(sum & 0xFFFF);
}

static void AppState_Save(void) {
    // 同步全局变量到 g_appState
    g_appState.lightSwitch = g_lightSwitch;
    g_appState.lightMode   = g_lightMode;
    g_appState.brightness  = g_brightness;
    g_appState.colorIndex  = g_colorIndex;
    g_appState.uartState   = s_widgetValueList[WIDGET_INDEX_UART];
    g_appState.powerState  = s_widgetValueList[WIDGET_INDEX_POWER];
    g_appState.reserved    = 0;  // 填充字段清零

    // 计算校验和（必须在所有字段赋值之后）
    g_appState.checksum = AppState_CalcChecksum(&g_appState);

    // 调试打印
    DebugUart_Printf("[FLASH SAVE] Switch=%d, Mode=%d, Bright=%d, Color=%d, UART=%d, Power=%d, Checksum=0x%04X\r\n",
                     g_appState.lightSwitch, g_appState.lightMode, g_appState.brightness,
                     g_appState.colorIndex, g_appState.uartState, g_appState.powerState,
                     g_appState.checksum);

    // 写入 Flash（32 字节 = 8 次 word 编程）
    __disable_irq();
    flash_unlock();
    flash_sector_erase(APP_STATE_FLASH_ADDR);
    flash_operation_wait_for(OPERATION_TIMEOUT);
    uint32_t *src = (uint32_t *)&g_appState;
    for (int i = 0; i < (int)(sizeof(AppState_t) / 4); i++) {
        flash_word_program(APP_STATE_FLASH_ADDR + i * 4, src[i]);
        flash_operation_wait_for(OPERATION_TIMEOUT);
    }
    flash_lock();
    __enable_irq();
}

static void AppState_Restore(void) {
    const AppState_t *saved = (const AppState_t *)APP_STATE_FLASH_ADDR;

    DebugUart_Printf("[FLASH READ] Magic=0x%08X, Checksum=0x%04X\r\n", saved->magic, saved->checksum);

    if (saved->magic == 0x5A5A5A5A) {
        uint16_t calced = AppState_CalcChecksum(saved);
        DebugUart_Printf("[FLASH READ] Calculated Checksum=0x%04X\r\n", calced);
        if (calced == saved->checksum) {
            memcpy(&g_appState, saved, sizeof(AppState_t));
            DebugUart_Printf("[FLASH READ] Restored OK\r\n");
            return;
        } else {
            DebugUart_Printf("[FLASH READ] Checksum mismatch, erase and use defaults\r\n");
            // 可选：擦除错误扇区，避免下次启动再次读到错误数据
            __disable_irq();
            flash_unlock();
            flash_sector_erase(APP_STATE_FLASH_ADDR);
            flash_lock();
            __enable_irq();
        }
    } else {
        DebugUart_Printf("[FLASH READ] Invalid magic, using defaults\r\n");
    }

    // 使用默认值
    memset(&g_appState, 0, sizeof(g_appState));
    g_appState.magic = 0x5A5A5A5A;
    g_appState.lightSwitch = 0;
    g_appState.lightMode   = 0;
    g_appState.brightness  = 100;
    g_appState.colorIndex  = 0;
    g_appState.uartState   = 0;
    g_appState.powerState  = 0;
    g_appState.reserved    = 0;
    g_appState.checksum    = AppState_CalcChecksum(&g_appState);
}

// 供 main.c 调用的硬件恢复函数
void AppState_RestoreToHardware(void) {
    AppState_Restore();  // 先从 Flash 读取到 g_appState

    DebugUart_Printf("[RESTORE] Switch=%d, Mode=%d, Bright=%d, Color=%d, UART(flash)=%d, Power=%d\r\n",
                     g_appState.lightSwitch, g_appState.lightMode, g_appState.brightness,
                     g_appState.colorIndex, g_appState.uartState, g_appState.powerState);

    // 恢复全局变量
    g_lightSwitch = g_appState.lightSwitch;
    g_lightMode   = g_appState.lightMode;
    g_brightness  = g_appState.brightness;
    g_colorIndex  = g_appState.colorIndex;

    // 应用到 LED 硬件
    if (g_lightSwitch) {
        RGB_LED_SetColorControlled(s_colorPresets[g_colorIndex]);
        RGB_LED_OnAll();
        RGB_LED_SetMode((uint8_t)(g_lightMode + 1));
    } else {
        RGB_LED_OffAll();
        RGB_LED_SetMode(LED_MODE_OFF);
    }
    RGB_LED_SetBrightnessAll((uint8_t)g_brightness);

    // PC13: 按 Flash 保存的 powerState 恢复
    Set_PC13(g_appState.powerState ? 1 : 0);

    /* PSDK UART (PA9/PA10): 上电时一律由 wk_usart1_init() + HalUart_UsartInit() 走默认初始化流程，
     * Flash 里保存的 uartState 仅作为 widget 显示状态被忽略；
     * 这样确保上次 Release 后断电，下一次开机 PSDK 一定能拉起来。
     * 同步 widget 显示为 ON、PC14 拉高，避免 App 上看到错误状态。 */
    Set_PC14(1);

    // 更新 s_widgetValueList（供 WidgetGetValue 返回）
    s_widgetValueList[WIDGET_INDEX_SWITCH]     = g_appState.lightSwitch;
    s_widgetValueList[WIDGET_INDEX_MODE]       = g_appState.lightMode;
    s_widgetValueList[WIDGET_INDEX_BRIGHTNESS] = g_appState.brightness;
    s_widgetValueList[WIDGET_INDEX_COLOR]      = g_appState.colorIndex;
    s_widgetValueList[WIDGET_INDEX_UART]       = 1;          /* 默认开 */
    s_widgetValueList[WIDGET_INDEX_POWER]      = g_appState.powerState;
}

/* Widget handler prototypes */
static T_DjiReturnCode WidgetSetValue(E_DjiWidgetType widgetType, uint32_t index, int32_t value, void *userData);
static T_DjiReturnCode WidgetGetValue(E_DjiWidgetType widgetType, uint32_t index, int32_t *value, void *userData);

static const T_DjiWidgetHandlerListItem s_widgetHandlerList[] = {
    {WIDGET_INDEX_SWITCH,     DJI_WIDGET_TYPE_SWITCH, WidgetSetValue, WidgetGetValue, NULL},
    {WIDGET_INDEX_MODE,       DJI_WIDGET_TYPE_LIST,   WidgetSetValue, WidgetGetValue, NULL},
    {WIDGET_INDEX_BRIGHTNESS, DJI_WIDGET_TYPE_SCALE,  WidgetSetValue, WidgetGetValue, NULL},
    {WIDGET_INDEX_COLOR,      DJI_WIDGET_TYPE_LIST,   WidgetSetValue, WidgetGetValue, NULL},
    {WIDGET_INDEX_UART,   		DJI_WIDGET_TYPE_SWITCH, WidgetSetValue, WidgetGetValue, NULL},
    {WIDGET_INDEX_POWER,  		DJI_WIDGET_TYPE_SWITCH, WidgetSetValue, WidgetGetValue, NULL},
};
static const uint32_t s_widgetHandlerListCount = sizeof(s_widgetHandlerList) / sizeof(T_DjiWidgetHandlerListItem);

/* ---------- Widget init ---------- */
static T_DjiReturnCode WarningLight_WidgetInit(void)
{
    T_DjiReturnCode ret;
    T_DjiWidgetBinaryArrayConfig widgetBinaryArrayConfig;
    T_DjiWidgetSpeakerHandler speakerHandler;

    if (s_widgetMutex == NULL) {
        s_widgetMutex = xSemaphoreCreateMutex();
        if (s_widgetMutex == NULL) {
            DebugUart_Printf("[ERROR] Widget mutex create failed\r\n");
            return DJI_ERROR_SYSTEM_MODULE_CODE_UNKNOWN;
        }
    }

    Speaker_InitState();

    ret = DjiWidget_Init();
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] DjiWidget_Init failed: %d\r\n", ret);
        return ret;
    }

    memset(&speakerHandler, 0, sizeof(speakerHandler));
    speakerHandler.GetSpeakerState  = Speaker_GetState;
    speakerHandler.SetWorkMode      = Speaker_SetWorkMode;
    speakerHandler.SetPlayMode      = Speaker_SetPlayMode;
    speakerHandler.SetVolume        = Speaker_SetVolume;
    speakerHandler.StartPlay        = Speaker_StartPlay;
    speakerHandler.StopPlay         = Speaker_StopPlay;
    speakerHandler.ReceiveTtsData   = Speaker_ReceiveTtsData;
    speakerHandler.ReceiveVoiceData = Speaker_ReceiveVoiceData;
    ret = DjiWidget_RegSpeakerHandler(&speakerHandler);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] RegSpeakerHandler failed: %d\r\n", ret);
        return ret;
    }

    memset(&widgetBinaryArrayConfig, 0, sizeof(widgetBinaryArrayConfig));
    widgetBinaryArrayConfig.binaryArrayCount = g_WidgetBinaryArrayCount;
    widgetBinaryArrayConfig.fileBinaryArrayList = g_WidgetFileBinaryArrayList;

    ret = DjiWidget_RegDefaultUiConfigByBinaryArray(&widgetBinaryArrayConfig);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] RegDefaultUiConfig failed: %d\r\n", ret);
        return ret;
    }

    ret = DjiWidget_RegHandlerList(s_widgetHandlerList, s_widgetHandlerListCount);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] RegHandlerList failed: %d\r\n", ret);
        return ret;
    }

    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

/* ---------- Widget callbacks ---------- */
static T_DjiReturnCode WidgetSetValue(E_DjiWidgetType widgetType, uint32_t index, int32_t value, void *userData)
{
    (void)widgetType;
    (void)userData;

    if (index >= WIDGET_COUNT) {
        return DJI_ERROR_SYSTEM_MODULE_CODE_INVALID_PARAMETER;
    }

    if (xSemaphoreTake(s_widgetMutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return DJI_ERROR_SYSTEM_MODULE_CODE_BUSY;
    }

    switch (index) {
    case WIDGET_INDEX_SWITCH:
        if (value < 0) value = 0;
        if (value > 1) value = 1;
        g_lightSwitch = value;
        s_widgetValueList[index] = value;
        if (g_lightSwitch) {
            /* 先设置灯3/灯4的颜色（灯1/灯2固定蓝，已在Init设置） */
            RGB_LED_SetColorControlled(s_colorPresets[g_colorIndex]);
            RGB_LED_OnAll();
            RGB_LED_SetMode((uint8_t)(g_lightMode + 1));
        } else {
            RGB_LED_OffAll();
            RGB_LED_SetMode(LED_MODE_OFF);
        }
        break;

    case WIDGET_INDEX_MODE:
        if (value < 0) value = 0;
        if (value > 4) value = 4;
        g_lightMode = value;
        s_widgetValueList[index] = value;
        if (g_lightSwitch) {
            RGB_LED_SetMode((uint8_t)(g_lightMode + 1));
        }
        break;

    case WIDGET_INDEX_COLOR:
        if (value >= 0 && value < (int32_t)COLOR_PRESET_COUNT) {
            g_colorIndex = value;
            s_widgetValueList[index] = value;
            /* 灯3/灯4应用新颜色（灯1/灯2固定蓝不变） */
            RGB_LED_SetColorControlled(s_colorPresets[g_colorIndex]);
        }
        break;

    case WIDGET_INDEX_BRIGHTNESS:
        if (value < 0) value = 0;
        if (value > 100) value = 100;
        g_brightness = value;
        s_widgetValueList[index] = value;
        RGB_LED_SetBrightnessAll((uint8_t)g_brightness);
        break;
		
		case WIDGET_INDEX_UART:
				/* value=1: PSDK UART online (USART1 driving PA9/PA10).
				 * value=0: release PA9/PA10 to Hi-Z so another device on the
				 *          shared physical UART line (e.g. DJI Speaker) can use it
				 *          without bus contention. RX is also released; on next
				 *          power-up uartState is forced back to 1 (see
				 *          AppState_RestoreToHardware) to avoid getting bricked. */
				if (value) {
					HalUart_Acquire();
				} else {
					HalUart_Release();
				}
				Set_PC14(value ? 1 : 0);
				DebugUart_Printf("[FUNC] UART toggle: %s (PC14=%d)\r\n",
				                 value ? "ACQUIRE" : "RELEASE", value ? 1 : 0);
				s_widgetValueList[index] = value;
				break;

		case WIDGET_INDEX_POWER:
				/* Same behavior as WIDGET_INDEX_UART: acquire/release the PSDK
				 * USART1 (PA9/PA10). PC13 is no longer driven from this widget. */
				if (value) {
					HalUart_Acquire();
				} else {
					HalUart_Release();
				}
				Set_PC14(value ? 1 : 0);
				DebugUart_Printf("[FUNC] Power toggle: %s (PC14=%d)\r\n",
				                 value ? "ACQUIRE" : "RELEASE", value ? 1 : 0);
				s_widgetValueList[index] = value;
				break;
    }

		AppState_Save();   // 保存所有状态到 Flash
    xSemaphoreGive(s_widgetMutex);
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

static T_DjiReturnCode WidgetGetValue(E_DjiWidgetType widgetType, uint32_t index, int32_t *value, void *userData)
{
    (void)widgetType;
    (void)userData;

    if (index >= WIDGET_COUNT) {
        return DJI_ERROR_SYSTEM_MODULE_CODE_INVALID_PARAMETER;
    }

    if (xSemaphoreTake(s_widgetMutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return DJI_ERROR_SYSTEM_MODULE_CODE_BUSY;
    }

    *value = s_widgetValueList[index];

    xSemaphoreGive(s_widgetMutex);
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

/* ---------- Fill user info ---------- */
static T_DjiReturnCode FillUserInfo(T_DjiUserInfo *userInfo)
{
    memset(userInfo, 0, sizeof(T_DjiUserInfo));

    strncpy(userInfo->appName, USER_APP_NAME, sizeof(userInfo->appName) - 1);
    memcpy(userInfo->appId, USER_APP_ID, strlen(USER_APP_ID));
    memcpy(userInfo->appKey, USER_APP_KEY, strlen(USER_APP_KEY));
    memcpy(userInfo->appLicense, USER_APP_LICENSE, strlen(USER_APP_LICENSE));
    strncpy(userInfo->developerAccount, USER_DEVELOPER_ACCOUNT, sizeof(userInfo->developerAccount) - 1);
    memcpy(userInfo->baudRate, USER_BAUD_RATE, strlen(USER_BAUD_RATE));

    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}

/* ---------- PSDK Init Task ---------- */
void PsdkApp_InitTask(void *argument)
{

    T_DjiReturnCode ret;
    static T_DjiUserInfo userInfo;
    static T_DjiOsalHandler osalHandler;
    static T_DjiHalUartHandler uartHandler;
    static T_DjiHalUsbBulkHandler usbBulkHandler;
    static T_DjiHalI2cHandler i2cHandler;
    static T_DjiFirmwareVersion firmwareVersion;
    uint8_t ccData[32];
    uint16_t ccLen;
    uint8_t ccRet;
    uint8_t foundCount;
    uint8_t scanAddr;

    (void)argument;

    DebugUart_SendString("task start\r\n");

    RGB_LED_OffAll();
    RGB_LED_SetMode(LED_MODE_OFF);
    DebugUart_Printf("[TEST] LED self test done.\r\n");

		AppState_RestoreToHardware();
    /* Init DJI SDK CC */
    DebugUart_Printf("[INIT] DJI SDK CC (I2C)...\r\n");
    DJI_SDK_CC_Init();
    DJI_SDK_CC_Reset();
    vTaskDelay(pdMS_TO_TICKS(100));

    
    /* I2C Bus Scan - 诊断I2C总线 */
    DebugUart_SendString("[DEBUG] Scanning I2C bus...\r\n");
    foundCount = 0;
    for (scanAddr = 0x03; scanAddr < 0x78; scanAddr++) {
        if (SoftI2C_IsDeviceReady(scanAddr)) {
            DebugUart_Printf("[DEBUG] Found I2C device at 0x%02X\r\n", scanAddr);
            foundCount++;
        }
    }
    if (foundCount == 0) {
        DebugUart_SendString("[DEBUG] No I2C devices found!\r\n");
        DebugUart_SendString("[DEBUG] Possible causes:\r\n");
        DebugUart_SendString("[DEBUG]   1. LED on PA0/PA1 interfering with I2C\r\n");
        DebugUart_SendString("[DEBUG]   2. Missing external pull-up resistors (4.7k)\r\n");
        DebugUart_SendString("[DEBUG]   3. DJI SDK CC chip not powered or wrong I2C address\r\n");
    } else {
        DebugUart_Printf("[DEBUG] Total %d I2C device(s) found\r\n", foundCount);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    
    if (DJI_SDK_CC_IsPresent()) {
        DebugUart_Printf("[INIT] DJI SDK CC detected OK.\r\n");
        memset(ccData, 0, sizeof(ccData));
        ccLen = 0;
        ccRet = DJI_SDK_CC_GetAuthData(ccData, &ccLen);
        if (ccRet == DJI_SDK_CC_OK) {
            DebugUart_Printf("[INIT] CC read OK len=%d 0x%02X 0x%02X\r\n", ccLen, ccData[0], ccData[1]);
        } else {
            DebugUart_Printf("[INIT] CC read FAILED ret=%d\r\n", ccRet);
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    } else {
        DebugUart_Printf("[INIT] DJI SDK CC NOT found!\r\n");
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    /* Init OSAL handler */
    memset(&osalHandler, 0, sizeof(osalHandler));
    osalHandler.TaskCreate = Osal_TaskCreate;    //�������ĺ���ָ�븳ֵ��PSDK
    osalHandler.TaskDestroy = Osal_TaskDestroy;
    osalHandler.TaskSleepMs = Osal_TaskSleepMs;
    osalHandler.MutexCreate = Osal_MutexCreate;
    osalHandler.MutexDestroy = Osal_MutexDestroy;
    osalHandler.MutexLock = Osal_MutexLock;
    osalHandler.MutexUnlock = Osal_MutexUnlock;
    osalHandler.SemaphoreCreate = Osal_SemaphoreCreate;
    osalHandler.SemaphoreDestroy = Osal_SemaphoreDestroy;
    osalHandler.SemaphoreWait = Osal_SemaphoreWait;
    osalHandler.SemaphoreTimedWait = Osal_SemaphoreTimedWait;
    osalHandler.SemaphorePost = Osal_SemaphorePost;
    osalHandler.Malloc = Osal_Malloc;
    osalHandler.Free = Osal_Free;
    osalHandler.GetTimeMs = Osal_GetTimeMs;
    osalHandler.GetTimeUs = Osal_GetTimeUs;
    osalHandler.GetRandomNum = Osal_GetRandomNum;

    /* Init UART handler */
    memset(&uartHandler, 0, sizeof(uartHandler));
    uartHandler.UartInit = HalUart_Init;
    uartHandler.UartDeInit = HalUart_DeInit;
    uartHandler.UartWriteData = HalUart_WriteData;
    uartHandler.UartReadData = HalUart_ReadData;
    uartHandler.UartGetStatus = HalUart_GetStatus;
    uartHandler.UartGetDeviceInfo = HalUart_GetDeviceInfo;

    /* Init USB Bulk handler (stub - no physical USB) */
    memset(&usbBulkHandler, 0, sizeof(usbBulkHandler));
    usbBulkHandler.UsbBulkInit = HalUsbBulk_Init;
    usbBulkHandler.UsbBulkDeInit = HalUsbBulk_DeInit;
    usbBulkHandler.UsbBulkWriteData = HalUsbBulk_WriteData;
    usbBulkHandler.UsbBulkReadData = HalUsbBulk_ReadData;
    usbBulkHandler.UsbBulkGetDeviceInfo = HalUsbBulk_GetDeviceInfo;

    /* Init I2C handler (for DJI SDK CC - security chip) */
    memset(&i2cHandler, 0, sizeof(i2cHandler));
    i2cHandler.I2cInit = HalI2c_Init;
    i2cHandler.I2cDeInit = HalI2c_DeInit;
    i2cHandler.I2cWriteData = HalI2c_WriteData;
    i2cHandler.I2cReadData = HalI2c_ReadData;

    /* Firmware version */   //version
    memset(&firmwareVersion, 0, sizeof(firmwareVersion));
    firmwareVersion.majorVersion = 1;
    firmwareVersion.minorVersion = 0;
    firmwareVersion.modifyVersion = 0;
    firmwareVersion.debugVersion = 0;

    /* Step 1: Register platform handlers */
    DebugUart_Printf("[INIT] Register OSAL handler...\r\n");
    ret = DjiPlatform_RegOsalHandler(&osalHandler);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] OSAL handler failed: %d\r\n", ret);
        goto out;
    }

    DebugUart_Printf("[INIT] Register UART handler...\r\n");
    ret = DjiPlatform_RegHalUartHandler(&uartHandler);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] UART handler failed: %d\r\n", ret);
        goto out;
    }

    /* Register USB Bulk handler (stub) */
//    DebugUart_Printf("[INIT] Register USB Bulk handler...\r\n");
//    ret = DjiPlatform_RegHalUsbBulkHandler(&usbBulkHandler);
//    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
//        DebugUart_Printf("[ERROR] USB Bulk handler failed: %d\r\n", ret);
//        goto out;
//    }

    /* Register I2C handler for DJI SDK CC security chip */
    DebugUart_Printf("[INIT] Register I2C handler...\r\n");
    ret = DjiPlatform_RegHalI2cHandler(&i2cHandler);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] I2C handler failed: %d\r\n", ret);
        goto out;
    }

    /* Step 2: Fill user info and init core */
    DebugUart_Printf("[INIT] Fill user info...\r\n");
    ret = FillUserInfo(&userInfo);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] Fill user info failed: %d\r\n", ret);
        goto out;
    }

    DebugUart_Printf("[INIT] Waiting for drone connection...\r\n");
    vTaskDelay(pdMS_TO_TICKS(2000));  /* 等待无人机通信稳定 */

    /* 打印 UART 调试信息 */
    {
        uint32_t rxCnt, txCnt;
        HalUart_GetDebugCounters(&rxCnt, &txCnt);
        DebugUart_Printf("[DEBUG] UART before init: TX=%u, RX=%u\r\n", txCnt, rxCnt);
    }

    DebugUart_Printf("[INIT] DJI Core init...\r\n");
    ret = DjiCore_Init(&userInfo);

    /* 打印 UART 调试信息 */
    {
        uint32_t rxCnt, txCnt;
        HalUart_GetDebugCounters(&rxCnt, &txCnt);
        DebugUart_Printf("[DEBUG] UART after init: TX=%u, RX=%u\r\n", txCnt, rxCnt);
    }

    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] DJI Core init failed\r\n");
        DebugUart_Printf("[ERROR] Error code: 0x%08X%08X\r\n", (uint32_t)(ret >> 32), (uint32_t)(ret & 0xFFFFFFFF));
        DebugUart_Printf("[ERROR] Possible causes:\r\n");
        DebugUart_Printf("[ERROR]   1. Drone not connected or not powered on\r\n");
        DebugUart_Printf("[ERROR]   2. UART communication failed (check PA9/PA10)\r\n");
        DebugUart_Printf("[ERROR]   3. Baud rate mismatch (need 921600)\r\n");
        DebugUart_Printf("[ERROR]   4. App ID/Key/License invalid\r\n");
        DebugUart_Printf("[ERROR]   5. Security chip authentication failed\r\n");
        DebugUart_Printf("[INFO] Waiting for binding in DJI Assistant 2...\r\n");
        DebugUart_Printf("[INFO] Please bind the device in DJI Assistant 2, then restart.\r\n");
        /* 不退出，持续运行以便 DJI Assistant 2 检测 */
//        while (1) {
//            vTaskDelay(pdMS_TO_TICKS(1000));
//        }
				goto out;
    }

    DebugUart_Printf("[INIT] Set firmware version...\r\n");
    ret = DjiCore_SetFirmwareVersion(firmwareVersion);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] Set firmware version failed: %d\r\n", ret);
        goto out;
    }

    DebugUart_Printf("[INIT] Set serial number...\r\n");
    ret = DjiCore_SetSerialNumber("RGBLED001");
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] Set serial number failed: %d\r\n", ret);
        goto out;
    }

    ret = DjiCore_SetAlias("RGBLED");
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        goto out;
    }

    /* Step 3: Init Widget */
    DebugUart_Printf("[INIT] Widget init...\r\n");
    ret = WarningLight_WidgetInit();
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] Widget init failed: %d\r\n", ret);
        goto out;
    }

    /* Step 4: Start application */
    DebugUart_Printf("[INIT] Application start...\r\n");
    ret = DjiCore_ApplicationStart();
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        DebugUart_Printf("[ERROR] Application start failed: %d\r\n", ret);
        goto out;
    }

    DebugUart_Printf("[INIT] System ready!\r\n");
    DebugUart_Printf("========================================\r\n\r\n");

    /* Keep task alive - monitor connection and re-register widget on reconnect */
    {
        bool lastConnected = true;
        bool isConnected;

        while (1) {
            if (DjiAircraftInfo_GetConnectionStatus(&isConnected) == DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
                if (lastConnected && !isConnected) {
                    DebugUart_Printf("[WARN] Disconnected from aircraft\r\n");
                    lastConnected = false;
                } else if (!lastConnected && isConnected) {
                    DebugUart_Printf("[INFO] Reconnected to aircraft, re-init widget...\r\n");
                    vTaskDelay(pdMS_TO_TICKS(1000));
                    if (WarningLight_WidgetInit() == DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS &&
                        DjiCore_ApplicationStart() == DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
                        DebugUart_Printf("[INFO] Widget re-registered OK\r\n");
                    } else {
                        DebugUart_Printf("[WARN] Widget re-register failed\r\n");
                    }
                    lastConnected = true;
                }
            }
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

out:
    DebugUart_Printf("[ERROR] System init failed, task exit.\r\n");
    vTaskDelete(NULL);
}

/* ---------- RGB LED Control Task ---------- */
void RGB_LED_Task(void *argument)
{
    (void)argument;

    while (1) {
        RGB_LED_Update();
        vTaskDelay(pdMS_TO_TICKS(10));   /* mode logic only — GPIO mux is in TMR7 ISR */
//		DebugUart_SendString("main BBBBB\r\n");
//		vTaskDelay(pdMS_TO_TICKS(3000));

    }
}
