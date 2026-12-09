# 系统整体工作流程

> 项目：警示灯 + 外设电源/UART 控制 PSDK 模块
> 平台：AT32F435CGT7 + FreeRTOS + DJI Payload SDK
> 文档版本：含 Speaker、Flash 状态保存、PC13/PC14 开关
> 更新日期：2026-05-07

---

## 一、整体架构

```
┌──────────────────────────────────────────────────────────┐
│                     DJI Pilot App                        │
│  Switch │ Mode │ Brightness │ Color │ UART │ Power │喊话器│
└─────────────────────────┬────────────────────────────────┘
                          │ 无线 (PSDK)
┌─────────────────────────┼────────────────────────────────┐
│                  MCU (AT32F435CGT7)                      │
│  ┌─────────────────────────────────────────────────────┐ │
│  │  PSDK : DjiCore / DjiWidget / DjiPlatform / Logger  │ │
│  ├─────────────────────────────────────────────────────┤ │
│  │  HAL  : HalUart / HalI2c / OSAL / GPIO / PWM / Flash│ │
│  ├─────────────────────────────────────────────────────┤ │
│  │  APP  : psdk_app.c / rgb_led.c / dji_sdk_cc.c       │ │
│  └─────────────────────────────────────────────────────┘ │
│         UART(PD2/PD3) │ I2C(PH0/PH1) │ GPIO │ TMR2/3-PWM │
└─────────────────────────┬────────────────────────────────┘
                          │
                ┌─────────┴──────────┬───────────┬─────────┐
                │                    │           │         │
            无人机 PSDK           4 颗 RGB     PC13       PC14
            (UART 921600)         (PWM调光)   电源开关   UART开关
```

---

## 二、启动总流程（main → FreeRTOS）

```
main()
 ├─ wk_system_clock_config()        系统时钟
 ├─ wk_periph_clock_config()        外设时钟
 ├─ wk_nvic_config()                中断优先级
 ├─ wk_timebase_init()              SysTick
 ├─ wk_gpio_config()                GPIO（含 PC13/PC14/PC15 默认置高）
 ├─ wk_usart1_init()                USART1（PSDK 通信）
 ├─ wk_tmr2_init() / wk_tmr3_init() PWM 通道（亮度）
 ├─ RGB_LED_Init()                  灯珠 GPIO + 默认状态
 ├─ DebugUart_Init()                调试串口
 └─ wk_freertos_init()              创建任务并启动调度器
       ├─ PsdkApp_InitTask         初始化 + 主控
       └─ RGB_LED_Task             10ms 周期刷灯
```

---

## 三、PsdkApp_InitTask 详细流程

```
1.  打印 "task start"
2.  RGB_LED 自检：OffAll + LED_MODE_OFF
3.  AppState_RestoreToHardware()        ← 从 Flash 恢复上次状态
        ├─ 读 0x080FF800 (Magic + Checksum)
        ├─ 校验通过则 memcpy → g_appState
        ├─ 否则使用默认值并重新写入
        └─ 同步：g_lightSwitch / g_lightMode / g_brightness / g_colorIndex
                  Set_PC13(power), Set_PC14(uart)
                  RGB_LED_OnAll/OffAll/SetMode/SetBrightnessAll
                  s_widgetValueList[6] 全部回填
4.  DJI_SDK_CC_Init() + DJI_SDK_CC_Reset()         安全芯片复位
5.  I2C 总线扫描 (0x03~0x77)                        诊断打印
6.  DJI_SDK_CC_IsPresent() + GetAuthData()         读取 32B 鉴权数据
7.  注册 OSAL Handler   (FreeRTOS 适配)
8.  注册 UART Handler   (PSDK 通信 PD2/PD3)
9.  注册 I2C Handler    (安全芯片)
10. FillUserInfo()      appName / appId / appKey / appLicense / 921600
11. 等待 2s → 让无人机链路稳定
12. DjiCore_Init(&userInfo)                        身份认证 + 链路建立
13. DjiCore_SetFirmwareVersion(1.0.0.0)
14. DjiCore_SetSerialNumber("RGBLED001")
15. DjiCore_SetAlias("RGBLED")
16. WarningLight_WidgetInit()                      创建互斥锁 + 注册 Widget + Speaker
17. DjiCore_ApplicationStart()                     启动 PSDK 通信
18. 进入连接监控循环（每 1s 一次）：
        断开 → 打印 [WARN]
        重连 → 重新 WidgetInit + ApplicationStart
```

---

## 四、Widget 注册表

| 索引 | 名称 | 类型 | 作用对象 |
|------|------|--------|---------------------------|
| 0 | SWITCH      | SWITCH | 总开关：开/关 LED |
| 1 | MODE        | LIST   | LED 模式（稳定/闪烁/呼吸/流水/警示） |
| 2 | BRIGHTNESS  | SCALE  | 0~100 PWM 亮度 |
| 3 | COLOR       | LIST   | 8 种预设颜色 |
| 4 | UART        | SWITCH | **PC14 高低电平**（控制 UART 相关电路） |
| 5 | POWER       | SWITCH | **PC13 高低电平**（控制电源相关电路） |

另外注册了 **Speaker Handler**（喊话器）：StartPlay / StopPlay / Volume / TTS 数据接收 / Voice 数据接收，音频缓冲 64KB。

---

## 五、Widget 回调流程（用户操作链路）

```
DJI Pilot 用户操作
        │
        ▼
PSDK 内部任务 → WidgetSetValue(type, index, value)
        │
        ▼
xSemaphoreTake(s_widgetMutex, 100ms)   ← 互斥锁保护
        │
        ▼
switch (index) {
  case SWITCH      → g_lightSwitch=v;  RGB_LED_OnAll/OffAll + SetMode
  case MODE        → g_lightMode=v;    RGB_LED_SetMode(v+1)
  case COLOR       → g_colorIndex=v;   RGB_LED_SetColorControlled(...)
  case BRIGHTNESS  → g_brightness=v;   RGB_LED_SetBrightnessAll(v)
  case UART        → Set_PC14(v)       打印日志
  case POWER       → Set_PC13(v)       打印日志
}
        │
        ▼
s_widgetValueList[index] = value
        │
        ▼
AppState_Save()                ← 立即把 6 项参数写入 Flash 0x080FF800
        │
        ▼
xSemaphoreGive(s_widgetMutex)
```

DJI Pilot 查询当前值时调用 `WidgetGetValue()`，直接返回 `s_widgetValueList[index]`。

---

## 六、Flash 状态持久化

### 数据结构（32 字节，4 字节对齐）

```c
typedef struct {
    uint32_t magic;          // 0x5A5A5A5A
    uint16_t checksum;       // 累加和（跳过 checksum/reserved）
    uint16_t reserved;
    int32_t  lightSwitch;    // 0/1
    int32_t  lightMode;      // 0~4
    int32_t  brightness;     // 0~100
    int32_t  colorIndex;     // 0~7
    int32_t  uartState;      // PC14
    int32_t  powerState;     // PC13
} AppState_t;
```

### 存储流程

| 操作 | 时机 | 关键步骤 |
|------|------|----------|
| **Save** | 每次 WidgetSetValue 结束 | 关中断 → flash_unlock → sector_erase → 8×word_program → flash_lock → 开中断 |
| **Restore** | InitTask 启动后立即 | 校验 magic + checksum，通过则恢复，否则用默认值重写 |
| **Apply** | Restore 完毕 | 调用 LED API 与 Set_PC13/Set_PC14 把状态真正落到硬件 |

存储地址：`0x080FF800`（AT32F435 1MB Flash 末扇区，避开代码区）。

---

## 七、RGB_LED_Task（10ms 周期）

```
while (1) {
    RGB_LED_Update();      // 根据当前 mode 分发
    vTaskDelay(10ms);
}

RGB_LED_Update() →
    ├─ LED_MODE_OFF      UpdateMode_Off()
    ├─ LED_MODE_STEADY   UpdateMode_Steady()
    ├─ LED_MODE_BLINK    UpdateMode_Blink()
    ├─ LED_MODE_BREATH   UpdateMode_Breath()
    ├─ LED_MODE_FLOW     UpdateMode_Flow()
    └─ LED_MODE_WARNING  UpdateMode_Warning()
```

灯1/灯2 固定蓝色（背景）；灯3/灯4 跟随用户选择的颜色和模式变化。

---

## 八、关键引脚 / 资源映射

| 资源 | 引脚 / 配置 | 用途 |
|------|---------------|------|
| PSDK UART | PD2(TX) / PD3(RX) @921600 | 与无人机通信 |
| 调试 UART | UART5 | 串口日志 |
| 软件 I2C  | PH0(SDA) / PH1(SCL) @0x2A | DJI 安全芯片 |
| 安全芯片复位 | PC15 | 上电后置高 |
| **PC13** | 推挽输出，默认高 | **POWER 开关 → 外设供电控制** |
| **PC14** | 推挽输出，默认高 | **UART 开关 → UART 电路控制** |
| RGB LED  | PA1~PA6 / PB10~PB15 | 4 颗灯珠 |
| PWM      | TMR2 / TMR3 通道 | LED 亮度 |
| Flash 状态区 | 0x080FF800（32B） | AppState 持久化 |

---

## 九、连接断开 / 重连机制

```
每 1s 调用 DjiAircraftInfo_GetConnectionStatus(&isConnected)

  断开 (true → false) :  打印 [WARN] Disconnected
  重连 (false → true) :  延时 1s
                          重新 WarningLight_WidgetInit()
                          重新 DjiCore_ApplicationStart()
                          打印 [INFO] Widget re-registered OK
```

确保无人机重启或飞行链路抖动后，App 上的控件不会失效。

---

## 十、控制链路总览

```
  ┌───────────── 用户 ─────────────┐
  │     DJI Pilot App 操作         │
  └────────────────┬───────────────┘
                   │ PSDK 协议(UART)
        ┌──────────▼──────────┐
        │  WidgetSetValue()   │← 互斥锁
        └──────┬──────┬───────┘
               │      └──────────────┐
               │                     │
     ┌─────────▼────────┐     ┌──────▼───────┐
     │ RGB_LED API      │     │ Set_PC13/14  │
     │ (颜色/模式/亮度) │     │ (电源/UART)  │
     └─────────┬────────┘     └──────┬───────┘
               │                     │
        ┌──────▼─────┐        ┌──────▼──────┐
        │ 4×RGB 灯珠 │        │  外设电路   │
        └────────────┘        └─────────────┘

     同步：AppState_Save() → Flash 0x080FF800（断电不丢）
```

---

## 十一、RGB LED 引脚完整映射

### 11.1 颜色控制（GPIO 数字输出，共 12 根）

来源：`project/src/rgb_led.c`

| 灯编号 | R 红 | G 绿 | B 蓝 | 端口 | 备注 |
|:---:|:---:|:---:|:---:|:---:|:---|
| LED1 | PA2 | PA3 | PA5 | GPIOA | Init 默认蓝色（固定） |
| LED2 | PA4 | PA7 | PA6 | GPIOA | Init 默认蓝色（固定），G/B 顺序倒置 |
| LED3 | PB10 | PB11 | PB13 | GPIOB | 跟随 App 选择的颜色 |
| LED4 | PB12 | PB15 | PB14 | GPIOB | 跟随 App 选择的颜色，G/B 顺序倒置 |

GPIO 配置（`wk_gpio.c`）：
- `GPIO_OUTPUT_PUSH_PULL`
- `GPIO_DRIVE_STRENGTH_MODERATE`
- `GPIO_PULL_NONE`

### 11.2 亮度控制（PWM 输出，共 4 根）

来源：`project/src/wk_tmr.c`

| 灯编号 | 定时器 / 通道 | 引脚 | 复用 | 软件 API |
|:---:|:---:|:---:|:---:|:---|
| LED1 | TMR3_CH3 | PB0 | GPIO_MUX_2 | `wk_pwm_set_brightness_led1()` |
| LED2 | TMR3_CH4 | PB1 | GPIO_MUX_2 | `wk_pwm_set_brightness_led2()` |
| LED3 | TMR2_CH1 | PB8 | GPIO_MUX_1 | `wk_pwm_set_brightness_led3()` |
| LED4 | TMR2_CH2 | PB9 | GPIO_MUX_1 | `wk_pwm_set_brightness_led4()` |

`wk_pwm_set_all_brightness()` 一次性设置全部 4 路。

### 11.3 引脚总数

| 类别 | 数量 | 引脚清单 |
|---|---|---|
| RGB 颜色 GPIO | 12 | PA2, PA3, PA4, PA5, PA6, PA7, PB10, PB11, PB12, PB13, PB14, PB15 |
| PWM 亮度 | 4 | PB0, PB1, PB8, PB9 |
| **LED 总计** | **16** | — |

### 11.4 全板引脚一览（含非 LED 资源）

| 资源 | 引脚 | 方向 / 复用 | 用途 |
|---|---|---|---|
| 软件 I2C SCL | PA0 | 开漏 + 内部上拉 | DJI 安全芯片（地址 0x2A） |
| 软件 I2C SDA | PA1 | 开漏 + 内部上拉 | DJI 安全芯片 |
| RGB GPIO ×12 | PA2~PA7, PB10~PB15 | 推挽输出 | 4 颗灯的 R/G/B |
| PWM ×4 | PB0, PB1, PB8, PB9 | TMR3/TMR2 复用 | 4 颗灯的亮度 |
| PSDK UART | PD2(TX) / PD3(RX) | 921600 | 与无人机通信 |
| 调试 UART5 | — | — | 串口日志 |
| 安全芯片复位 | PC15 | 推挽，默认高 | DJI CC RST |
| **POWER 开关** | **PC13** | 推挽，默认高 | App Widget 5 → 外设电源 |
| **UART 开关** | **PC14** | 推挽，默认高 | App Widget 4 → UART 电路 |

### 11.5 注意事项 ⚠️

1. **LED2 / LED4 的 G/B 顺序与 LED1/LED3 不一致**（PA7/PA6 与 PB15/PB14），软件已在 `s_ledPins[]` 表里做了适配，硬件改板或换灯珠时要按表来。
2. **PB0/PB1/PB8/PB9 不能再当普通 GPIO**，已被 TMR2/TMR3 占用作 PWM。
3. **PA0/PA1（软件 I2C）与 PA2 相邻**，理论上 LED1 红色翻转可能在 I2C 边沿瞬间引入串扰；如果 I2C 偶发失败可以优先排查这里。
4. **早期文档 `software_flow.md` 写的是 PH0/PH1 做 I2C**，与现在的 `PA0/PA1` 不一致，以代码为准。
5. **驱动能力**：`GPIO_DRIVE_STRENGTH_MODERATE`，直接驱动 5mm 灯珠/小型 RGB 模块没问题；大功率灯条需要外部 MOS / 三极管。
6. **LED1/LED2 颜色被固定为蓝色**（`RGB_LED_Init` 里 `i<2 ? blue : black`），App 里"颜色"选项只影响 LED3/LED4。

---

## 十二、关键文件清单

| 文件 | 说明 |
|------|------|
| `project/src/main.c`           | 上电初始化、启动 FreeRTOS |
| `project/src/psdk_app.c`       | PSDK 主任务、Widget 回调、Speaker、Flash 持久化 |
| `project/src/rgb_led.c`        | LED 6 种模式实现 |
| `project/src/dji_sdk_cc.c`     | 安全芯片驱动（I2C 0x2A） |
| `project/src/wk_gpio.c`        | GPIO 配置 + `Set_PC13` / `Set_PC14` |
| `project/src/hal_uart.c`       | PSDK UART HAL |
| `project/src/hal_i2c.c`        | PSDK I2C HAL |
| `project/src/osal.c`           | FreeRTOS → PSDK OSAL 适配 |
| `project/inc/widget_config.json` | Widget UI 配置（6 项） |

---

*本文档基于源码（含 PC13/PC14 开关、Speaker、AppState Flash 持久化）整理*
