# 项目软件整体流程

## 流程概览

| 阶段 | 主要工作 |
|------|----------|
| 1. 系统上电 | MCU启动，FreeRTOS初始化 |
| 2. 硬件初始化 | LED GPIO、安全芯片I2C |
| 3. 注册处理器 | OSAL、UART、I2C Handler |
| 4. PSDK初始化 | 身份验证、建立通信 |
| 5. Widget初始化 | 注册UI配置和回调函数 |
| 6. 启动应用 | 开始与无人机通信 |
| 7. 任务循环 | 主任务 + LED控制任务 |
| 8. 用户控制 | Widget回调 - LED硬件输出 |

---

## 第一阶段：系统上电启动

- MCU上电
- 时钟初始化
- FreeRTOS启动
- 创建任务:
  - PsdkApp_InitTask (初始化任务)
  - RGB_LED_Task (LED控制任务)

---

## 第二阶段：硬件初始化

### RGB_LED_Init()
- GPIO初始化 (PA1-PA6, PB10-PB15)
- PWM初始化 (亮度控制)
- 状态清零 (s_leds[])
- 默认设置 (颜色=白色, 亮度=100%)

### DJI_SDK_CC_Init()
- 软件I2C初始化 (PH0=SDA, PH1=SCL)
- 复位引脚置高 (PC15=RST)

### DJI_SDK_CC_Reset()
- RST_LOW() -> 延时1ms
- RST_HIGH() -> 延时1ms

---

## 第三阶段：注册平台处理器

### 3.1 注册OSAL Handler

`DjiPlatform_RegOsalHandler(&osalHandler)`

| 类别 | 函数指针 | 对应FreeRTOS函数 |
|------|----------|------------------|
| 任务管理 | TaskCreate | xTaskCreate |
| 任务管理 | TaskDestroy | vTaskDelete |
| 任务管理 | TaskSleepMs | vTaskDelay |
| 互斥锁 | MutexCreate | xSemaphoreCreateMutex |
| 互斥锁 | MutexLock | xSemaphoreTake |
| 互斥锁 | MutexUnlock | xSemaphoreGive |
| 信号量 | SemaphoreCreate | xSemaphoreCreateBinary |
| 信号量 | SemaphoreWait | xSemaphoreTake |
| 信号量 | SemaphorePost | xSemaphoreGive |
| 内存 | Malloc | pvPortMalloc |
| 内存 | Free | vPortFree |
| 时间 | GetTimeMs | xTaskGetTickCount |

### 3.2 注册UART Handler

`DjiPlatform_RegHalUartHandler(&uartHandler)`

| 函数指针 | 说明 |
|----------|------|
| UartInit | 初始化串口 |
| UartDeInit | 反初始化串口 |
| UartWriteData | 发送数据 |
| UartReadData | 接收数据 |

用途: 与无人机通信 (PSDK协议)
引脚: PD2(TX), PD3(RX)

### 3.3 注册I2C Handler

`DjiPlatform_RegHalI2cHandler(&i2cHandler)`

| 函数指针 | 说明 |
|----------|------|
| I2cInit | 初始化I2C |
| I2cWriteData | 写入数据 |
| I2cReadData | 读取数据 |

用途: 与DJI SDK CC安全加密芯片通信
引脚: PH0(SDA), PH1(SCL)
I2C地址: 0x2A

---

## 第四阶段：PSDK核心初始化

### FillUserInfo(&userInfo)

填充开发者信息:
- appName = "warning_light"
- appId = "182655"
- appKey = "d8b072af..."
- appLicense = "CYAvqC+EPz..."
- baudRate = "921600"

### DjiCore_Init(&userInfo)

执行内容:
1. 读取安全芯片认证数据 (32字节)
2. 与DJI服务器进行身份验证
   - 验证 App ID + App Key (应用身份)
   - 验证 App License (授权范围)
   - 验证安全芯片数据 (硬件身份)
3. 建立与无人机的通信链路
4. 初始化PSDK内部模块

### 其他设置

- DjiCore_SetFirmwareVersion() - 固件版本 1.0.0.0
- DjiCore_SetSerialNumber("RGB_LED_00001") - 序列号
- DjiCore_SetAlias("RGB_LED") - 别名

---

## 第五阶段：Widget初始化

### WarningLight_WidgetInit()

**步骤1: 创建互斥锁**
`s_widgetMutex = xSemaphoreCreateMutex()`

**步骤2: 初始化Widget模块**
`DjiWidget_Init()`

**步骤3: 注册UI配置**
`DjiWidget_RegDefaultUiConfigByBinaryArray()`

加载内容:
- widget_config.json (二进制数组形式)
- Widget 0: 开关 (SWITCH)
- Widget 1: 模式 (LIST)
- Widget 2: 亮度 (SCALE)
- Widget 3: 颜色 (LIST)

**步骤4: 注册处理器列表**
`DjiWidget_RegHandlerList()`

| 索引 | 类型 | 回调函数 |
|------|------|----------|
| 0 | SWITCH | WidgetSetValue / GetValue |
| 1 | LIST(Mode) | WidgetSetValue / GetValue |
| 2 | SCALE | WidgetSetValue / GetValue |
| 3 | LIST(Color) | WidgetSetValue / GetValue |

---

## 第六阶段：启动应用

### DjiCore_ApplicationStart()

执行内容:
- 启动PSDK内部任务
- 开始与无人机通信
- Widget界面在DJI Pilot App上显示
- 等待用户操作

---

## 第七阶段：运行时任务循环

### PsdkApp_InitTask (主任务)

``c
while (1) {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
``

作用: 保持任务存活，防止任务退出

### RGB_LED_Task (LED控制任务)

``c
while (1) {
    RGB_LED_Update();
    vTaskDelay(pdMS_TO_TICKS(10));
}
``

作用: 每10ms更新一次LED显示状态

---

## 第八阶段：用户控制流程

### 控制链路

`
DJI Pilot App -> PSDK Widget系统 -> WidgetSetValue() -> RGB_LED_xxx() -> 硬件输出
`

### WidgetSetValue() 处理逻辑

| 索引 | 操作 | 调用函数 |
|------|------|----------|
| WIDGET_INDEX_SWITCH | 开关控制 | RGB_LED_OnAll() / OffAll() |
| WIDGET_INDEX_MODE | 模式选择 | RGB_LED_SetMode() |
| WIDGET_INDEX_BRIGHTNESS | 亮度调节 | RGB_LED_SetBrightnessAll() |
| WIDGET_INDEX_COLOR | 颜色选择 | RGB_LED_SetColorAll() |

### RGB_LED_Update() 模式分发

| 模式 | 函数 |
|------|------|
| LED_MODE_OFF | UpdateMode_Off() |
| LED_MODE_STEADY | UpdateMode_Steady() |
| LED_MODE_BLINK | UpdateMode_Blink() |
| LED_MODE_BREATH | UpdateMode_Breath() |
| LED_MODE_FLOW | UpdateMode_Flow() |
| LED_MODE_WARNING | UpdateMode_Warning() |

---

## 整体架构

`
┌─────────────────────────────────────────────────────────┐
│                    DJI Pilot App                        │
│                    (遥控器端)                            │
└─────────────────────────┬───────────────────────────────┘
                          │ 无线通信
                          │
┌─────────────────────────┼───────────────────────────────┐
│                  MCU (AT32F435)                         │
│                          │                              │
│  ┌───────────────────────┼───────────────────────────┐  │
│  │              PSDK Layer                            │  │
│  │  DjiCore | DjiWidget | DjiPlatform | DjiLogger    │  │
│  └───────────────────────┬───────────────────────────┘  │
│                          │                              │
│  ┌───────────────────────┼───────────────────────────┐  │
│  │              HAL Layer                             │  │
│  │  HalUart | HalI2c | OSAL | GPIO/PWM               │  │
│  └───────────────────────┬───────────────────────────┘  │
│                          │                              │
│  ┌───────────────────────┼───────────────────────────┐  │
│  │          Application Layer                         │  │
│  │  psdk_app.c | rgb_led.c | dji_sdk_cc.c            │  │
│  └───────────────────────┬───────────────────────────┘  │
│                          │                              │
│  ┌───────────────────────┼───────────────────────────┐  │
│  │              Hardware                              │  │
│  │  UART | I2C | GPIO | PWM                          │  │
│  └───────────────────────┴───────────────────────────┘  │
│                                                         │
└─────────────────────────┬───────────────┬───────────────┘
                          │               │
              ┌───────────┴───────┐  ┌────┴────┐
              │     无人机        │  │ RGB LED │
              │    (DJI产品)      │  │ (4灯珠) │
              └───────────────────┘  └─────────┘
`

---

## 关键文件说明

| 文件 | 说明 |
|------|------|
| project/src/psdk_app.c | 主应用文件，包含初始化和Widget回调 |
| project/src/rgb_led.c | LED驱动，包含各种显示模式 |
| project/src/dji_sdk_cc.c | 安全加密芯片驱动 |
| project/src/hal_uart.c | UART硬件抽象层 |
| project/src/hal_i2c.c | I2C硬件抽象层 |
| project/src/osal.c | 操作系统抽象层 (FreeRTOS适配) |
| project/inc/widget_config.json | Widget UI配置 |

---

*文档生成时间: 2025*