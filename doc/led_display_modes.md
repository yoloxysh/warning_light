# RGB LED 灯光显示模式详解

## 模式总览

| 模式编号 | 模式名称 | 英文名称 | 周期 | 频率 | 特点 |
|----------|----------|----------|------|------|------|
| 0 | 关闭 | OFF | - | - | 全部熄灭 |
| 1 | 常亮 | STEADY | - | - | 固定颜色亮度 |
| 2 | 闪烁 | BLINK | 500ms | 1Hz | 亮灭交替 |
| 3 | 呼吸 | BREATH | ~5s | 0.2Hz | 渐亮渐暗 |
| 4 | 流水 | FLOW | 1200ms | - | 依次点亮 |
| 5 | 警告 | WARNING | 250ms | 2Hz | 红蓝交替闪烁 |

---

## 模式0: OFF (关闭)

### 效果描述
所有LED熄灭，无任何光效输出。

### 示意图

```
┌────┐ ┌────┐ ┌────┐ ┌────┐
│    │ │    │ │    │ │    │
│ ○  │ │ ○  │ │ ○  │ │ ○  │
└────┘ └────┘ └────┘ └────┘
LED0   LED1   LED2   LED3
```

### 代码实现
```c
static void UpdateMode_Off(void)
{
    ClearAllPins();              // 清除所有GPIO引脚
    wk_pwm_set_all_brightness(0); // 关闭PWM输出
}
```

---

## 模式1: STEADY (常亮)

### 效果描述
所有LED保持固定颜色和亮度，颜色由用户通过Widget选择，亮度由滑块控制。

### 示意图

```
┌────┐ ┌────┐ ┌────┐ ┌────┐
│████│ │████│ │████│ │████│
│ ●  │ │ ●  │ │ ●  │ │ ●  │
└────┘ └────┘ └────┘ └────┘
LED0   LED1   LED2   LED3

颜色: 用户选择 (红/绿/蓝/黄/紫/青/白/橙)
亮度: 0-100% (由滑块控制)
```

### 代码实现
```c
static void UpdateMode_Steady(void)
{
    uint8_t i;
    for (i = 0; i < LED_COUNT; i++) {
        if (s_leds[i].enabled) {
            SetRGPIOPins(i, s_leds[i].color.r, s_leds[i].color.g, s_leds[i].color.b);
        } else {
            SetRGPIOPins(i, 0, 0, 0);
        }
    }
    // 设置PWM亮度
    if (s_leds[0].enabled) wk_pwm_set_brightness_led1(s_leds[0].brightness);
    if (s_leds[1].enabled) wk_pwm_set_brightness_led2(s_leds[1].brightness);
    if (s_leds[2].enabled) wk_pwm_set_brightness_led3(s_leds[2].brightness);
    if (s_leds[3].enabled) wk_pwm_set_brightness_led4(s_leds[3].brightness);
}
```

---

## 模式2: BLINK (闪烁)

### 效果描述
所有LED同步闪烁，亮灭交替，周期500ms（亮250ms，灭250ms），频率1Hz。

### 时序图

```
时间轴:
       ┌────────┐           ┌────────┐
       │  ON    │           │  ON    │
  ─────┘        └───────────┘        └────
       ←500ms→←──500ms──→
       (1Hz频率)
```

### 示意图

```
状态A (亮):                   状态B (灭):
┌────┐ ┌────┐ ┌────┐ ┌────┐    ┌────┐ ┌────┐ ┌────┐ ┌────┐
│████│ │████│ │████│ │████│    │    │ │    │ │    │ │    │
│ ●  │ │ ●  │ │ ●  │ │ ●  │    │ ○  │ │ ○  │ │ ○  │ │ ○  │
└────┘ └────┘ └────┘ └────┘    └────┘ └────┘ └────┘ └────┘
LED0   LED1   LED2   LED3      LED0   LED1   LED2   LED3

时间: 0-250ms                   时间: 250-500ms
```

### 关键参数
```c
#define BLINK_PERIOD_TICKS  50   // 50 × 10ms = 500ms = 1Hz
```

### 代码实现
```c
static void UpdateMode_Blink(void)
{
    uint8_t i;

    s_blinkCounter++;
    if (s_blinkCounter >= BLINK_PERIOD_TICKS) {
        s_blinkCounter = 0;
        s_blinkState = !s_blinkState;  // 翻转状态
    }

    if (s_blinkState) {
        // 点亮所有LED
        for (i = 0; i < LED_COUNT; i++) {
            if (s_leds[i].enabled) {
                SetRGPIOPins(i, s_leds[i].color.r, s_leds[i].color.g, s_leds[i].color.b);
            }
        }
        // 设置亮度
        if (s_leds[0].enabled) wk_pwm_set_brightness_led1(s_leds[0].brightness);
        if (s_leds[1].enabled) wk_pwm_set_brightness_led2(s_leds[1].brightness);
        if (s_leds[2].enabled) wk_pwm_set_brightness_led3(s_leds[2].brightness);
        if (s_leds[3].enabled) wk_pwm_set_brightness_led4(s_leds[3].brightness);
    } else {
        // 熄灭所有LED
        ClearAllPins();
        wk_pwm_set_all_brightness(0);
    }
}
```

---

## 模式3: BREATH (呼吸)

### 效果描述
所有LED同步渐亮渐暗，呈现呼吸效果，完整周期约5秒。

### 亮度变化曲线

```
亮度(%)
  100 │         ╱╲           ╱╲
      │        ╱  ╲         ╱  ╲
   50 │       ╱    ╲       ╱    ╲
      │      ╱      ╲     ╱      ╲
    0 │─────╱────────╲───╱────────╲───► 时间
           ← 约5秒 →
```

### 示意图

```
渐亮阶段:              最亮:              渐暗阶段:
   ╭─────╮              █████              ╰─────╯
  ╱       ╲            █████             ╲       ╱
 ╱         ╲          █████               ╲     ╱
╯           ╰        █████                 ╲───╱

亮度: 0→100%          亮度: 100%         亮度: 100%→0%
时间: 0-2.5s          时间: 2.5s         时间: 2.5-5s
```

### 关键参数
```c
#define BREATH_STEP         2    // 每次亮度变化步长
#define BREATH_MAX          100  // 最大亮度值
#define BREATH_PERIOD_TICKS 1    // 每10ms更新一次
```

### 代码实现
```c
static void UpdateMode_Breath(void)
{
    uint8_t i;

    // 更新亮度级别
    s_breathLevel += s_breathDir * BREATH_STEP;
    
    // 边界检测，改变方向
    if (s_breathLevel >= BREATH_MAX) {
        s_breathLevel = BREATH_MAX;
        s_breathDir = -1;  // 开始变暗
    }
    if (s_breathLevel == 0) {
        s_breathDir = 1;   // 开始变亮
    }

    // 设置颜色
    for (i = 0; i < LED_COUNT; i++) {
        if (s_leds[i].enabled) {
            SetRGPIOPins(i, s_leds[i].color.r, s_leds[i].color.g, s_leds[i].color.b);
        }
    }

    // 设置PWM亮度
    uint8_t adj = (uint8_t)((uint16_t)s_breathLevel * 100 / BREATH_MAX);
    if (s_leds[0].enabled) wk_pwm_set_brightness_led1(adj);
    if (s_leds[1].enabled) wk_pwm_set_brightness_led2(adj);
    if (s_leds[2].enabled) wk_pwm_set_brightness_led3(adj);
    if (s_leds[3].enabled) wk_pwm_set_brightness_led4(adj);
}
```

---

## 模式4: FLOW (流水)

### 效果描述
LED依次点亮，形成流水效果，每个LED点亮300ms，完整周期1200ms。

### 时序图

```
时间轴:

T=0ms:          T=300ms:        T=600ms:        T=900ms:        T=1200ms:
┌────┐          ┌────┐          ┌────┐          ┌────┐          ┌────┐
│████│          │    │          │    │          │    │          │████│
│ ●  │          │ ○  │          │ ○  │          │ ○  │          │ ●  │
└────┘          └────┘          └────┘          └────┘          └────┘
┌────┐          ┌────┐          ┌────┐          ┌────┐          ┌────┐
│    │          │████│          │    │          │    │          │    │
│ ○  │          │ ●  │          │ ○  │          │ ○  │          │ ○  │
└────┘          └────┘          └────┘          └────┘          └────┘
┌────┐          ┌────┐          ┌────┐          ┌────┐          ┌────┐
│    │          │    │          │████│          │    │          │    │
│ ○  │          │ ○  │          │ ●  │          │ ○  │          │ ○  │
└────┘          └────┘          └────┘          └────┘          └────┘
┌────┐          ┌────┐          ┌────┐          ┌────┐          ┌────┐
│    │          │    │          │    │          │████│          │    │
│ ○  │          │ ○  │          │ ○  │          │ ●  │          │ ○  │
└────┘          └────┘          └────┘          └────┘          └────┘
LED0            LED1            LED2            LED3            LED0
                                                    (循环)
```

### 动态效果示意

```
●  ○  ○  ○   →   ○  ●  ○  ○   →   ○  ○  ●  ○   →   ○  ○  ○  ●   →   ●  ○  ○  ○
LED0 LED1 LED2 LED3
 ↓              ↓              ↓              ↓               ↓
0ms          300ms          600ms          900ms          1200ms
```

### 关键参数
```c
#define FLOW_PERIOD_TICKS   30   // 30 × 10ms = 300ms
```

### 代码实现
```c
static void UpdateMode_Flow(void)
{
    s_flowCounter++;
    if (s_flowCounter >= FLOW_PERIOD_TICKS) {
        s_flowCounter = 0;
        s_flowIndex = (s_flowIndex + 1) % LED_COUNT;  // 切换到下一个LED
    }

    // 先关闭所有LED
    ClearAllPins();
    wk_pwm_set_all_brightness(0);

    // 点亮当前LED
    if (s_leds[s_flowIndex].enabled) {
        SetRGPIOPins(s_flowIndex, s_leds[s_flowIndex].color.r,
                     s_leds[s_flowIndex].color.g, s_leds[s_flowIndex].color.b);
        switch (s_flowIndex) {
        case 0: wk_pwm_set_brightness_led1(s_leds[0].brightness); break;
        case 1: wk_pwm_set_brightness_led2(s_leds[1].brightness); break;
        case 2: wk_pwm_set_brightness_led3(s_leds[2].brightness); break;
        case 3: wk_pwm_set_brightness_led4(s_leds[3].brightness); break;
        }
    }
}
```

---

## 模式5: WARNING (警告)

### 效果描述
LED以红蓝交替闪烁，用于紧急警示场景，切换周期250ms，频率2Hz。

### 时序图

```
时间轴:

T=0ms:                      T=250ms:                    T=500ms:
┌────┐ ┌────┐ ┌────┐ ┌────┐    ┌────┐ ┌────┐ ┌────┐ ┌────┐    ┌────┐ ┌────┐ ┌────┐ ┌────┐
│████│ │████│ │████│ │████│    │████│ │████│ │████│ │████│    │████│ │████│ │████│ │████│
│ ●  │ │ ●  │ │ ●  │ │ ●  │    │ ●  │ │ ●  │ │ ●  │ │ ●  │    │ ●  │ │ ●  │ │ ●  │ │ ●  │
│ 红 │ │ 蓝 │ │ 红 │ │ 蓝 │    │ 蓝 │ │ 红 │ │ 蓝 │ │ 红 │    │ 红 │ │ 蓝 │ │ 红 │ │ 蓝 │
└────┘ └────┘ └────┘ └────┘    └────┘ └────┘ └────┘ └────┘    └────┘ └────┘ └────┘ └────┘
LED0   LED1   LED2   LED3      LED0   LED1   LED2   LED3      LED0   LED1   LED2   LED3
```

### 示意图

```
状态A (奇数位置红，偶数位置蓝):     状态B (奇数位置蓝，偶数位置红):
┌────┐ ┌────┐ ┌────┐ ┌────┐        ┌────┐ ┌────┐ ┌────┐ ┌────┐
│████│ │████│ │████│ │████│        │████│ │████│ │████│ │████│
│ ●  │ │ ●  │ │ ●  │ │ ●  │        │ ●  │ │ ●  │ │ ●  │ │ ●  │
│ 红 │ │ 蓝 │ │ 红 │ │ 蓝 │        │ 蓝 │ │ 红 │ │ 蓝 │ │ 红 │
└────┘ └────┘ └────┘ └────┘        └────┘ └────┘ └────┘ └────┘
LED0   LED1   LED2   LED3          LED0   LED1   LED2   LED3

时间: 0-250ms                       时间: 250-500ms
```

### 关键参数
```c
#define WARNING_PERIOD_TICKS 25   // 25 × 10ms = 250ms = 2Hz
```

### 代码实现
```c
static void UpdateMode_Warning(void)
{
    s_warningCounter++;
    if (s_warningCounter >= WARNING_PERIOD_TICKS) {
        s_warningCounter = 0;
        s_warningState = !s_warningState;  // 翻转状态
    }

    ClearAllPins();
    wk_pwm_set_all_brightness(0);

    if (s_warningState) {
        // 状态A: 奇数位置红，偶数位置蓝
        uint8_t i;
        for (i = 0; i < LED_COUNT; i++) {
            if (!s_leds[i].enabled) continue;
            if (i % 2 == 0) {
                rgb_color_t red = COLOR_RED;
                SetRGPIOPins(i, red.r, red.g, red.b);
            } else {
                rgb_color_t blue = COLOR_BLUE;
                SetRGPIOPins(i, blue.r, blue.g, blue.b);
            }
        }
    } else {
        // 状态B: 奇数位置蓝，偶数位置红
        uint8_t i;
        for (i = 0; i < LED_COUNT; i++) {
            if (!s_leds[i].enabled) continue;
            if (i % 2 == 0) {
                rgb_color_t blue = COLOR_BLUE;
                SetRGPIOPins(i, blue.r, blue.g, blue.b);
            } else {
                rgb_color_t red = COLOR_RED;
                SetRGPIOPins(i, red.r, red.g, red.b);
            }
        }
    }
    // 设置亮度为100%
    for (i = 0; i < LED_COUNT; i++) {
        if (!s_leds[i].enabled) continue;
        switch (i) {
        case 0: wk_pwm_set_brightness_led1(100); break;
        case 1: wk_pwm_set_brightness_led2(100); break;
        case 2: wk_pwm_set_brightness_led3(100); break;
        case 3: wk_pwm_set_brightness_led4(100); break;
        }
    }
}
```

---

## 模式切换流程

```
┌─────────────┐                    ┌──────────────────┐
│ DJI Pilot   │   用户选择模式      │   Widget系统     │
│   App       │ ─────────────────► │   (PSDK库)       │
└─────────────┘                    └────────┬─────────┘
                                            │
                                            │ 回调
                                            ▼
                         ┌──────────────────────────────┐
                         │  WidgetSetValue()            │
                         │  case WIDGET_INDEX_MODE:     │
                         │    RGB_LED_SetMode(value+1); │
                         └──────────────┬───────────────┘
                                        │
                                        ▼
                         ┌──────────────────────────────┐
                         │  RGB_LED_SetMode(mode)       │
                         │  {                           │
                         │    s_mode = mode;            │
                         │    重置所有计数器;            │
                         │  }                           │
                         └──────────────┬───────────────┘
                                        │
                                        ▼
                         ┌──────────────────────────────┐
                         │  RGB_LED_Task (每10ms)       │
                         │  switch (s_mode) {           │
                         │    case 0: UpdateMode_Off()  │
                         │    case 1: UpdateMode_Steady()│
                         │    case 2: UpdateMode_Blink() │
                         │    case 3: UpdateMode_Breath()│
                         │    case 4: UpdateMode_Flow()  │
                         │    case 5: UpdateMode_Warning()│
                         │  }                           │
                         └──────────────────────────────┘
```

---

## 应用场景

| 模式 | 应用场景 |
|------|----------|
| OFF | 设备休眠、关闭状态 |
| STEADY | 正常照明、定位指示 |
| BLINK | 注意提醒、寻机信号 |
| BREATH | 氛围灯光、状态指示 |
| FLOW | 装饰效果、方向引导 |
| WARNING | 紧急警示、故障报警 |

---

*文档生成时间: 2025*
