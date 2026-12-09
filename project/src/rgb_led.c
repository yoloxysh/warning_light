#include "rgb_led.h"
#include "wk_tmr.h"
#include "at32f435_437.h"

/* GPIO pin mapping table: {port, R_pin, G_pin, B_pin} */
typedef struct {
    gpio_type *port;
    uint16_t r_pin;
    uint16_t g_pin;
    uint16_t b_pin;
} led_pin_map_t;

/* LED0: PA2(R), PA3(G), PA4(B) - PA0/PA1 used for I2C */
static const led_pin_map_t s_ledPins[LED_COUNT] = {
    {GPIOA, GPIO_PINS_2,  GPIO_PINS_3,  GPIO_PINS_5},
    {GPIOA, GPIO_PINS_4,  GPIO_PINS_7,  GPIO_PINS_6},
    {GPIOB, GPIO_PINS_10, GPIO_PINS_11, GPIO_PINS_13},
    {GPIOB, GPIO_PINS_12, GPIO_PINS_15, GPIO_PINS_14},
};

/* LED state */
typedef struct {
    rgb_color_t color;
    uint8_t brightness;
    uint8_t enabled;
} led_state_t;

static led_state_t s_leds[LED_COUNT];
static uint8_t s_mode = LED_MODE_OFF;

/* RGB time-multiplex phase: 0=R, 1=G, 2=B.
 * Rotated by RGB_LED_MuxIsrTick() (called from TMR7 ISR @ 5kHz).
 * Used by the renderer when 2 or 3 channels of one LED are active
 * simultaneously, so the lowest-Vf channel (red) does NOT hog all
 * the shared current and starve green/blue. */
static volatile uint8_t s_muxPhase = 0;

/* Shadow color buffer: written by mode logic in task context,
 * read by the ISR every 200µs. Each entry packs R/G/B into one
 * 32-bit word so the write is a single STR instruction (atomic
 * w.r.t. the ISR — no need for critical sections). */
static volatile uint32_t s_shadowColor[LED_COUNT] = {0, 0, 0, 0};

/* Mode runtime variables */
static uint8_t s_blinkState = 0;
static uint16_t s_blinkCounter = 0;
#define BLINK_PERIOD_TICKS  50  /* 50 * 10ms = 500ms = 1Hz */

static int8_t s_breathDir = 1;
static uint8_t s_breathLevel = 0;
#define BREATH_STEP         2
#define BREATH_MAX          100

static uint8_t s_flowIndex = 0;
static uint16_t s_flowCounter = 0;
#define FLOW_PERIOD_TICKS   30  /* 30 * 10ms = 300ms */

static uint16_t s_warningCounter = 0;
static uint8_t s_warningState = 0;
#define WARNING_PERIOD_TICKS 25 /* 25 * 10ms = 250ms = 2Hz */

static void SetRGPIOPins(uint8_t index, uint8_t r, uint8_t g, uint8_t b)
{
    /* Write to the shadow buffer only. The actual GPIO writes happen
     * in the TMR7 ISR (RGB_LED_MuxIsrTick) at 5kHz. Packing into one
     * 32-bit word makes the write atomic w.r.t. the ISR (single STR
     * instruction on Cortex-M), so no critical section is needed. */
    if (index >= LED_COUNT) return;
    s_shadowColor[index] = ((uint32_t)b << 16) |
                           ((uint32_t)g << 8)  |
                           ((uint32_t)r);
}

/* Render the shadow buffer to the GPIOs at the current mux phase.
 * Called only from RGB_LED_MuxIsrTick (TMR7 ISR context). */
static void RenderShadowToGpio(void)
{
    uint8_t i;
    uint8_t phase = s_muxPhase;

    for (i = 0; i < LED_COUNT; i++) {
        uint32_t packed = s_shadowColor[i];
        uint8_t r = (uint8_t)(packed & 0xFF);
        uint8_t g = (uint8_t)((packed >> 8) & 0xFF);
        uint8_t b = (uint8_t)((packed >> 16) & 0xFF);
        uint8_t activeCount = (r ? 1 : 0) + (g ? 1 : 0) + (b ? 1 : 0);
        gpio_type *port = s_ledPins[i].port;

        gpio_bits_reset(port, s_ledPins[i].r_pin);
        gpio_bits_reset(port, s_ledPins[i].g_pin);
        gpio_bits_reset(port, s_ledPins[i].b_pin);

        if (activeCount == 0) continue;

        if (activeCount == 1) {
            /* Pure R / G / B: drive solid for full brightness — no mux */
            if (r)      gpio_bits_set(port, s_ledPins[i].r_pin);
            else if (g) gpio_bits_set(port, s_ledPins[i].g_pin);
            else        gpio_bits_set(port, s_ledPins[i].b_pin);
            continue;
        }

        /* 2 or 3 channels active: light only the channel for current phase. */
        switch (phase) {
        case 0: if (r) gpio_bits_set(port, s_ledPins[i].r_pin); break;
        case 1: if (g) gpio_bits_set(port, s_ledPins[i].g_pin); break;
        case 2: if (b) gpio_bits_set(port, s_ledPins[i].b_pin); break;
        default: break;
        }
    }
}

void RGB_LED_MuxIsrTick(void)
{
    s_muxPhase++;
    if (s_muxPhase >= 3) s_muxPhase = 0;
    RenderShadowToGpio();
}

static void ClearAllPins(void)
{
    uint8_t i;
    for (i = 0; i < LED_COUNT; i++) {
        SetRGPIOPins(i, 0, 0, 0);
    }
}

void RGB_LED_Init(void)
{
    uint8_t i;
    rgb_color_t black = COLOR_BLACK;
    rgb_color_t blue  = COLOR_BLUE;

    for (i = 0; i < LED_COUNT; i++) {
        s_leds[i].color      = (i < 2) ? blue : black;
        s_leds[i].brightness = 100;
        s_leds[i].enabled    = 0;
    }

    ClearAllPins();
    wk_pwm_set_all_brightness(0);
}

void RGB_LED_SetColor(uint8_t index, rgb_color_t color)
{
    if (index >= LED_COUNT) return;
    s_leds[index].color = color;
}

void RGB_LED_SetColorAll(rgb_color_t color)
{
    uint8_t i;
    for (i = 0; i < LED_COUNT; i++) {
        s_leds[i].color = color;
    }
}

void RGB_LED_SetColorRGB(uint8_t index, uint8_t r, uint8_t g, uint8_t b)
{
    rgb_color_t c;
    c.r = r;
    c.g = g;
    c.b = b;
    RGB_LED_SetColor(index, c);
}

void RGB_LED_SetColorControlled(rgb_color_t color)
{
//    s_leds[0].color = color;
//    s_leds[1].color = color;
    s_leds[2].color = color;
    s_leds[3].color = color;
}

void RGB_LED_SetBrightness(uint8_t index, uint8_t brightness)
{
    if (index >= LED_COUNT) return;
    if (brightness > 100) brightness = 100;
    s_leds[index].brightness = brightness;
}

void RGB_LED_SetBrightnessAll(uint8_t brightness)
{
    uint8_t i;
    for (i = 0; i < LED_COUNT; i++) {
        RGB_LED_SetBrightness(i, brightness);
    }
}

void RGB_LED_On(uint8_t index)
{
    if (index >= LED_COUNT) return;
    s_leds[index].enabled = 1;
}

void RGB_LED_Off(uint8_t index)
{
    if (index >= LED_COUNT) return;
    s_leds[index].enabled = 0;
}

void RGB_LED_OnAll(void)
{
    /* 灯1/灯2固定蓝色，始终enabled（由SetMode保证） */
    s_leds[0].enabled = 1;
    s_leds[1].enabled = 1;
    s_leds[2].enabled = 1;
    s_leds[3].enabled = 1;
}

void RGB_LED_OffAll(void)
{
    /* 关闭所有灯（主开关关闭时） */
    s_leds[0].enabled = 0;
    s_leds[1].enabled = 0;
    s_leds[2].enabled = 0;
    s_leds[3].enabled = 0;
}

void RGB_LED_SetMode(uint8_t mode)
{
    s_mode = mode;
    s_blinkState = 0;
    s_blinkCounter = 0;
    s_breathLevel = 0;
    s_breathDir = 1;
    s_flowIndex = 0;
    s_flowCounter = 0;
    s_warningState = 0;
    s_warningCounter = 0;
    s_muxPhase = 0;

//    /* LED1/LED2 固定蓝灯，任何模式下都保持启用 */
    s_leds[0].enabled = 1;
    s_leds[1].enabled = 1;

    if (mode == LED_MODE_OFF) {
        /* 全灭：GPIO全关，PWM全关 */
        ClearAllPins();
        wk_pwm_set_all_brightness(0);
        s_leds[0].enabled = 0;
        s_leds[1].enabled = 0;
        s_leds[2].enabled = 0;
        s_leds[3].enabled = 0;
    }
}

uint8_t RGB_LED_GetMode(void)
{
    return s_mode;
}

static void UpdateMode_Off(void)
{
    ClearAllPins();
    wk_pwm_set_all_brightness(0);
}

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

    wk_pwm_set_brightness_led1(s_leds[0].enabled ? s_leds[0].brightness : 0);
    wk_pwm_set_brightness_led2(s_leds[1].enabled ? s_leds[1].brightness : 0);
    wk_pwm_set_brightness_led3(s_leds[2].enabled ? s_leds[2].brightness : 0);
    wk_pwm_set_brightness_led4(s_leds[3].enabled ? s_leds[3].brightness : 0);
}

static void UpdateMode_Blink(void)
{
    uint8_t i;

    s_blinkCounter++;
    if (s_blinkCounter >= BLINK_PERIOD_TICKS) {
        s_blinkCounter = 0;
        s_blinkState = !s_blinkState;
    }

    for (i = 0; i < LED_COUNT; i++) {
        if (s_leds[i].enabled && s_blinkState) {
            SetRGPIOPins(i, s_leds[i].color.r, s_leds[i].color.g, s_leds[i].color.b);
        } else {
            SetRGPIOPins(i, 0, 0, 0);
        }
    }
    wk_pwm_set_brightness_led1(s_leds[0].enabled ? (s_blinkState ? s_leds[0].brightness : 0) : 0);
    wk_pwm_set_brightness_led2(s_leds[1].enabled ? (s_blinkState ? s_leds[1].brightness : 0) : 0);
    wk_pwm_set_brightness_led3(s_leds[2].enabled ? (s_blinkState ? s_leds[2].brightness : 0) : 0);
    wk_pwm_set_brightness_led4(s_leds[3].enabled ? (s_blinkState ? s_leds[3].brightness : 0) : 0);
}

static void UpdateMode_Breath(void)
{
    uint8_t i;
    uint8_t breath_adj;
    uint8_t adj_brightness_1, adj_brightness_2, adj_brightness_3, adj_brightness_4;

    s_breathLevel += s_breathDir * BREATH_STEP;
    if (s_breathLevel >= BREATH_MAX) {
        s_breathLevel = BREATH_MAX;
        s_breathDir = -1;
    }
    if (s_breathLevel == 0 || s_breathLevel > BREATH_MAX) {
        s_breathLevel = 0;
        s_breathDir = 1;
    }

    for (i = 0; i < LED_COUNT; i++) {
        if (s_leds[i].enabled) {
            SetRGPIOPins(i, s_leds[i].color.r, s_leds[i].color.g, s_leds[i].color.b);
        }
    }

    breath_adj       = (uint8_t)((uint16_t)s_breathLevel * 100 / BREATH_MAX);
    adj_brightness_1 = (uint8_t)((uint16_t)breath_adj * s_leds[0].brightness / 100);
    adj_brightness_2 = (uint8_t)((uint16_t)breath_adj * s_leds[1].brightness / 100);
    adj_brightness_3 = (uint8_t)((uint16_t)breath_adj * s_leds[2].brightness / 100);
    adj_brightness_4 = (uint8_t)((uint16_t)breath_adj * s_leds[3].brightness / 100);

    wk_pwm_set_brightness_led1(s_leds[0].enabled ? adj_brightness_1 : 0);
    wk_pwm_set_brightness_led2(s_leds[1].enabled ? adj_brightness_2 : 0);
    wk_pwm_set_brightness_led3(s_leds[2].enabled ? adj_brightness_3 : 0);
    wk_pwm_set_brightness_led4(s_leds[3].enabled ? adj_brightness_4 : 0);
}

static void UpdateMode_Flow(void)
{
    s_flowCounter++;
    if (s_flowCounter >= FLOW_PERIOD_TICKS) {
        s_flowCounter = 0;
        s_flowIndex = (s_flowIndex + 1) % LED_COUNT;
    }

    ClearAllPins();
    wk_pwm_set_all_brightness(0);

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

static void UpdateMode_Warning(void)
{
    s_warningCounter++;
    if (s_warningCounter >= WARNING_PERIOD_TICKS) {
        s_warningCounter = 0;
        s_warningState = !s_warningState;
    }

    ClearAllPins();

    if (s_warningState) {
        uint8_t i;
        rgb_color_t red = COLOR_RED;
        rgb_color_t blue = COLOR_BLUE;
        for (i = 0; i < LED_COUNT; i++) {
            if (!s_leds[i].enabled) continue;
            if (i < 2) {
                SetRGPIOPins(i, blue.r, blue.g, blue.b);
            } else {
                rgb_color_t c = (i % 2 == 0) ? red : blue;
                SetRGPIOPins(i, c.r, c.g, c.b);
            }
        }
    } else {
        uint8_t i;
        rgb_color_t red = COLOR_RED;
        rgb_color_t blue = COLOR_BLUE;
        for (i = 0; i < LED_COUNT; i++) {
            if (!s_leds[i].enabled) continue;
            if (i < 2) {
                SetRGPIOPins(i, blue.r, blue.g, blue.b);
            } else {
                rgb_color_t c = (i % 2 == 0) ? blue : red;
                SetRGPIOPins(i, c.r, c.g, c.b);
            }
        }
    }

    wk_pwm_set_brightness_led1(s_leds[0].enabled ? 100 : 0);
    wk_pwm_set_brightness_led2(s_leds[1].enabled ? 100 : 0);
    wk_pwm_set_brightness_led3(s_leds[2].enabled ? 100 : 0);
    wk_pwm_set_brightness_led4(s_leds[3].enabled ? 100 : 0);
}

void RGB_LED_Update(void)
{
    /* Mode logic only updates the shadow color buffer / PWM here.
     * The actual GPIO writes (and time-mux phase rotation) are driven
     * by TMR7 ISR via RGB_LED_MuxIsrTick — see rgb_led.h. */
    switch (s_mode) {
    case LED_MODE_OFF:      UpdateMode_Off();      break;
    case LED_MODE_STEADY:   UpdateMode_Steady();   break;
    case LED_MODE_BLINK:    UpdateMode_Blink();     break;
    case LED_MODE_BREATH:   UpdateMode_Breath();    break;
    case LED_MODE_FLOW:     UpdateMode_Flow();      break;
    case LED_MODE_WARNING:  UpdateMode_Warning();   break;
    default:                UpdateMode_Off();       break;
    }
}
