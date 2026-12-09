#ifndef __RGB_LED_H
#define __RGB_LED_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* LED index definition */
#define LED_INDEX_1         0
#define LED_INDEX_2         1
#define LED_INDEX_3         2
#define LED_INDEX_4         3
#define LED_COUNT           4

/* LED mode definition */
#define LED_MODE_OFF        0
#define LED_MODE_STEADY     1
#define LED_MODE_BLINK      2
#define LED_MODE_BREATH     3
#define LED_MODE_FLOW       4
#define LED_MODE_WARNING    5

/* RGB color structure */
typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_color_t;

/* Predefined colors */
#define COLOR_BLACK         {0, 0, 0}
#define COLOR_RED           {255, 0, 0}
#define COLOR_GREEN         {0, 255, 0}
#define COLOR_BLUE          {0, 0, 255}
#define COLOR_YELLOW        {255, 255, 0}
#define COLOR_PURPLE        {255, 0, 255}
#define COLOR_CYAN          {0, 255, 255}
#define COLOR_WHITE         {255, 255, 255}
#define COLOR_ORANGE        {255, 165, 0}

/* Initialization */
void RGB_LED_Init(void);

/* Color control */
void RGB_LED_SetColor(uint8_t index, rgb_color_t color);
void RGB_LED_SetColorAll(rgb_color_t color);
void RGB_LED_SetColorRGB(uint8_t index, uint8_t r, uint8_t g, uint8_t b);
/* 仅设置灯3/灯4的颜色（灯1/灯2固定蓝灯） */
void RGB_LED_SetColorControlled(rgb_color_t color);

/* Brightness control (0-100%) */
void RGB_LED_SetBrightness(uint8_t index, uint8_t brightness);
void RGB_LED_SetBrightnessAll(uint8_t brightness);

/* On/Off control */
void RGB_LED_On(uint8_t index);
void RGB_LED_Off(uint8_t index);
void RGB_LED_OnAll(void);
void RGB_LED_OffAll(void);

/* Mode control */
void RGB_LED_SetMode(uint8_t mode);
uint8_t RGB_LED_GetMode(void);

/* Update task (call periodically, e.g., every 10ms) */
void RGB_LED_Update(void);

/* RGB time-mux ISR tick.
 * Must be called from a hardware timer interrupt (e.g. TMR7 @ 5kHz).
 * Rotates the R/G/B mux phase and re-renders the shadow color buffer
 * to GPIO. This is what gives flicker-free mixed colors — task-level
 * scheduling jitter (USART/PSDK preemption, flash writes) is bypassed. */
void RGB_LED_MuxIsrTick(void);

#ifdef __cplusplus
}
#endif

#endif /* __RGB_LED_H */
