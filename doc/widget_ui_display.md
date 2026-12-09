# 大疆无人机Widget触摸按钮显示说明

## 概述

本项目基于DJI PSDK (Payload SDK) Widget系统，在DJI Pilot App上显示触摸控制界面，用于控制RGB LED灯光模块。

## Widget界面示意图

```
┌─────────────────────────────────────────────┐
│           RGB LED 控制面板                  │
│                                             │
│  ┌───────────────────────────────────────┐  │
│  │ [开关]  ○──────────────●  ON          │  │
│  │         OFF            ON             │  │
│  └───────────────────────────────────────┘  │
│                   ↓ 开关控制 (SWITCH)        │
│                                             │
│  ┌───────────────────────────────────────┐  │
│  │ [模式]  [ 闪烁模式         ▼ ]        │  │
│  └───────────────────────────────────────┘  │
│                   ↓ 模式选择 (LIST)          │
│         ┌──────────────────────┐            │
│         │ ● 常亮               │            │
│         │ ○ 呼吸               │            │
│         │ ○ 闪烁               │            │
│         └──────────────────────┘            │
│                                             │
│  ┌───────────────────────────────────────┐  │
│  │ [亮度]  ├───●──────────────────┤ 50%  │  │
│  │         0%                      100%   │  │
│  └───────────────────────────────────────┘  │
│                   ↓ 亮度滑块 (SCALE)         │
│                                             │
│  ┌───────────────────────────────────────┐  │
│  │ [颜色]  [ 颜色选择         ▼ ]        │  │
│  └───────────────────────────────────────┘  │
│                   ↓ 颜色选择 (LIST)          │
│         ┌──────────────────────┐            │
│         │ ● 红色   (255,0,0)   │            │
│         │ ○ 绿色   (0,255,0)   │            │
│         │ ○ 蓝色   (0,0,255)   │            │
│         │ ○ 黄色   (255,255,0) │            │
│         │ ○ 紫色   (255,0,255) │            │
│         │ ○ 青色   (0,255,255) │            │
│         │ ○ 白色   (255,255,255)│            │
│         │ ○ 橙色   (255,165,0) │            │
│         └──────────────────────┘            │
│                                             │
└─────────────────────────────────────────────┘
```

## Widget类型说明

| 索引 | 名称 | 类型 | 功能 |
|------|------|------|------|
| 0 | 开关 | `DJI_WIDGET_TYPE_SWITCH` | 开启/关闭LED灯 |
| 1 | 模式 | `DJI_WIDGET_TYPE_LIST` | 选择灯光模式 |
| 2 | 亮度 | `DJI_WIDGET_TYPE_SCALE` | 调节亮度 0-100% |
| 3 | 颜色 | `DJI_WIDGET_TYPE_LIST` | 选择预设颜色 |

## 数据流架构

```
┌─────────────────┐     触摸事件      ┌─────────────────┐
│  DJI Pilot App  │ ───────────────→ │  Widget系统     │
│   (手机/平板)    │                  │  (PSDK库)       │
└─────────────────┘                  └────────┬────────┘
                                              │
                                              ↓ 调用回调
                                     ┌─────────────────┐
                                     │ WidgetSetValue  │
                                     │ (psdk_app.c)    │
                                     └────────┬────────┘
                                              │
                    ┌─────────────────────────┼─────────────────────────┐
                    ↓                         ↓                         ↓
           ┌───────────────┐         ┌───────────────┐         ┌───────────────┐
           │ g_lightSwitch │         │ g_lightMode   │         │ g_brightness  │
           │   开关状态     │         │   模式索引     │         │   亮度值       │
           └───────┬───────┘         └───────┬───────┘         └───────┬───────┘
                   │                         │                         │
                   └─────────────────────────┼─────────────────────────┘
                                             ↓
                                    ┌─────────────────┐
                                    │   RGB_LED模块   │
                                    │   (硬件控制)    │
                                    └─────────────────┘
```

## 核心代码实现

### Widget处理器注册 (psdk_app.c:52-58)

```c
static const T_DjiWidgetHandlerListItem s_widgetHandlerList[] = {
    {WIDGET_INDEX_SWITCH,     DJI_WIDGET_TYPE_SWITCH, WidgetSetValue, WidgetGetValue, NULL},
    {WIDGET_INDEX_MODE,       DJI_WIDGET_TYPE_LIST,   WidgetSetValue, WidgetGetValue, NULL},
    {WIDGET_INDEX_BRIGHTNESS, DJI_WIDGET_TYPE_SCALE,  WidgetSetValue, WidgetGetValue, NULL},
    {WIDGET_INDEX_COLOR,      DJI_WIDGET_TYPE_LIST,   WidgetSetValue, WidgetGetValue, NULL},
};
```

### 触摸事件处理 (psdk_app.c:89-131)

```c
static T_DjiReturnCode WidgetSetValue(E_DjiWidgetType widgetType, uint32_t index, int32_t value, void *userData)
{
    switch (index) {
    case WIDGET_INDEX_SWITCH:        // 开关控制
        g_lightSwitch = value;
        if (g_lightSwitch) {
            RGB_LED_OnAll();
            RGB_LED_SetMode(g_lightMode + 1);
        } else {
            RGB_LED_OffAll();
        }
        break;

    case WIDGET_INDEX_MODE:          // 模式选择
        g_lightMode = value;
        RGB_LED_SetMode(g_lightMode + 1);
        break;

    case WIDGET_INDEX_BRIGHTNESS:    // 亮度调节
        g_brightness = value;
        RGB_LED_SetBrightnessAll((uint8_t)g_brightness);
        break;

    case WIDGET_INDEX_COLOR:         // 颜色选择
        g_colorIndex = value;
        RGB_LED_SetColorAll(s_colorPresets[g_colorIndex]);
        break;
    }
    return DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
}
```

## 预设颜色表

| 索引 | 颜色名称 | RGB值 |
|------|----------|-------|
| 0 | 红色 | (255, 0, 0) |
| 1 | 绿色 | (0, 255, 0) |
| 2 | 蓝色 | (0, 0, 255) |
| 3 | 黄色 | (255, 255, 0) |
| 4 | 紫色 | (255, 0, 255) |
| 5 | 青色 | (0, 255, 255) |
| 6 | 白色 | (255, 255, 255) |
| 7 | 橙色 | (255, 165, 0) |

## 关键文件

| 文件 | 说明 |
|------|------|
| `project/src/psdk_app.c` | Widget初始化和回调实现 |
| `project/src/widget_file_binary_array.c` | Widget UI配置文件 |
| `psdk_lib/include/dji_widget.h` | DJI Widget API头文件 |

## 使用流程

1. 用户在DJI Pilot App上触摸Widget控件
2. PSDK库接收到触摸事件，调用`WidgetSetValue`回调
3. 回调函数更新全局变量并调用RGB LED控制函数
4. LED硬件响应新的设置

---
*文档生成时间: 2025*
