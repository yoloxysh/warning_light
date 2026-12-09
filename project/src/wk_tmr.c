/* add user code begin Header */
/**
  **************************************************************************
  * @file     wk_tmr.c
  * @brief    work bench config program
  **************************************************************************
  *                       Copyright notice & Disclaimer
  *
  * The software Board Support Package (BSP) that is made available to
  * download from Artery official website is the copyrighted work of Artery.
  * Artery authorizes customers to use, copy, and distribute the BSP
  * software and its related documentation for the purpose of design and
  * development in conjunction with Artery microcontrollers. Use of the
  * software is governed by this copyright notice and the following disclaimer.
  *
  * THIS SOFTWARE IS PROVIDED ON "AS IS" BASIS WITHOUT WARRANTIES,
  * GUARANTEES OR REPRESENTATIONS OF ANY KIND. ARTERY EXPRESSLY DISCLAIMS,
  * TO THE FULLEST EXTENT PERMITTED BY LAW, ALL EXPRESS, IMPLIED OR
  * STATUTORY OR OTHER WARRANTIES, GUARANTEES OR REPRESENTATIONS,
  * INCLUDING BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY,
  * FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT.
  *
  **************************************************************************
  */
/* add user code end Header */

/* Includes ------------------------------------------------------------------*/
#include "wk_tmr.h"

/* add user code begin 0 */

/* add user code end 0 */

/**
  * @brief  init tmr2 function.
  * @param  none
  * @retval none
  */
void wk_tmr2_init(void)
{
  gpio_init_type gpio_init_struct;
  tmr_output_config_type tmr_output_struct;

  crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);
  crm_periph_clock_enable(CRM_TMR2_PERIPH_CLOCK, TRUE);

  gpio_default_para_init(&gpio_init_struct);

  /* PB8: TMR2_CH1, PB9: TMR2_CH2 */
  gpio_pin_mux_config(GPIOB, GPIO_PINS_SOURCE8, GPIO_MUX_1);
  gpio_pin_mux_config(GPIOB, GPIO_PINS_SOURCE9, GPIO_MUX_1);

  gpio_init_struct.gpio_pins           = GPIO_PINS_8 | GPIO_PINS_9;
  gpio_init_struct.gpio_mode           = GPIO_MODE_MUX;
  gpio_init_struct.gpio_out_type       = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_pull           = GPIO_PULL_NONE;
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_MODERATE;
  gpio_init(GPIOB, &gpio_init_struct);

  /* TMR2: 10kHz PWM, ARR = 28799 */
  tmr_base_init(TMR2, PWM_ARR_VALUE, 0);
  tmr_cnt_dir_set(TMR2, TMR_COUNT_UP);
  tmr_clock_source_div_set(TMR2, TMR_CLOCK_DIV1);
  tmr_period_buffer_enable(TMR2, TRUE);

  /* CH1: PWM Mode 1 */
  tmr_output_struct.oc_mode          = TMR_OUTPUT_CONTROL_PWM_MODE_A;
  tmr_output_struct.oc_output_state  = TRUE;
  tmr_output_struct.occ_output_state = FALSE;
  tmr_output_struct.oc_polarity      = TMR_OUTPUT_ACTIVE_HIGH;
  tmr_output_struct.occ_polarity     = TMR_OUTPUT_ACTIVE_HIGH;
  tmr_output_struct.oc_idle_state    = FALSE;
  tmr_output_struct.occ_idle_state   = FALSE;
  tmr_output_channel_config(TMR2, TMR_SELECT_CHANNEL_1, &tmr_output_struct);
  tmr_channel_value_set(TMR2, TMR_SELECT_CHANNEL_1, 0);
  tmr_output_channel_buffer_enable(TMR2, TMR_SELECT_CHANNEL_1, TRUE);

  /* CH2: PWM Mode 1 */
  tmr_output_channel_config(TMR2, TMR_SELECT_CHANNEL_2, &tmr_output_struct);
  tmr_channel_value_set(TMR2, TMR_SELECT_CHANNEL_2, 0);
  tmr_output_channel_buffer_enable(TMR2, TMR_SELECT_CHANNEL_2, TRUE);

  tmr_counter_enable(TMR2, TRUE);
}

/**
  * @brief  init tmr3 function.
  * @param  none
  * @retval none
  */
void wk_tmr3_init(void)
{
  gpio_init_type gpio_init_struct;
  tmr_output_config_type tmr_output_struct;

  crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);
  crm_periph_clock_enable(CRM_TMR3_PERIPH_CLOCK, TRUE);

  gpio_default_para_init(&gpio_init_struct);

  /* PB0: TMR3_CH3, PB1: TMR3_CH4 */
  gpio_pin_mux_config(GPIOB, GPIO_PINS_SOURCE0, GPIO_MUX_2);
  gpio_pin_mux_config(GPIOB, GPIO_PINS_SOURCE1, GPIO_MUX_2);

  gpio_init_struct.gpio_pins           = GPIO_PINS_0 | GPIO_PINS_1;
  gpio_init_struct.gpio_mode           = GPIO_MODE_MUX;
  gpio_init_struct.gpio_out_type       = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_pull           = GPIO_PULL_NONE;
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_MODERATE;
  gpio_init(GPIOB, &gpio_init_struct);

  /* TMR3: 10kHz PWM, ARR = 28799 */
  tmr_base_init(TMR3, PWM_ARR_VALUE, 0);
  tmr_cnt_dir_set(TMR3, TMR_COUNT_UP);
  tmr_clock_source_div_set(TMR3, TMR_CLOCK_DIV1);
  tmr_period_buffer_enable(TMR3, TRUE);

  /* CH3: PWM Mode 1 */
  tmr_output_struct.oc_mode          = TMR_OUTPUT_CONTROL_PWM_MODE_A;
  tmr_output_struct.oc_output_state  = TRUE;
  tmr_output_struct.occ_output_state = FALSE;
  tmr_output_struct.oc_polarity      = TMR_OUTPUT_ACTIVE_HIGH;
  tmr_output_struct.occ_polarity     = TMR_OUTPUT_ACTIVE_HIGH;
  tmr_output_struct.oc_idle_state    = FALSE;
  tmr_output_struct.occ_idle_state   = FALSE;
  tmr_output_channel_config(TMR3, TMR_SELECT_CHANNEL_3, &tmr_output_struct);
  tmr_channel_value_set(TMR3, TMR_SELECT_CHANNEL_3, 0);
  tmr_output_channel_buffer_enable(TMR3, TMR_SELECT_CHANNEL_3, TRUE);

  /* CH4: PWM Mode 1 */
  tmr_output_channel_config(TMR3, TMR_SELECT_CHANNEL_4, &tmr_output_struct);
  tmr_channel_value_set(TMR3, TMR_SELECT_CHANNEL_4, 0);
  tmr_output_channel_buffer_enable(TMR3, TMR_SELECT_CHANNEL_4, TRUE);

  tmr_counter_enable(TMR3, TRUE);
}

/* add user code begin 1 */

/**
  * @brief  init tmr7 function: basic timer @ 1kHz for RGB LED time-mux ISR.
  *
  * APB1 timer clock is 115.2MHz (same domain as TMR2/TMR3 PWM, see
  * PWM_ARR_VALUE=11519 → 10kHz check).
  *
  * Frequency choice trade-off (audible noise vs. visible flicker):
  *   5 kHz → 1666 Hz/ch — no flicker, but loud audible whine (most ear-sensitive band)
  *   1 kHz → 333  Hz/ch — no flicker, mild high-pitched tone           ← current
  *   600 Hz → 200 Hz/ch — no flicker for static viewing, quiet
  *   300 Hz → 100 Hz/ch — borderline flicker, near-inaudible
  *
  * For 1 kHz IRQ at 115.2 MHz timer clock:
  *     div = 115_200_000 / 1000 = 115_200 = 5 × 23_040
  *     so prescaler = 4 (divide by 5), period = 23_039
  *     (presc + 1) × (period + 1) = 5 × 23_040 = 115_200 ✓
  *
  * The IRQ is wired in at32f435_437_int.c:TMR7_GLOBAL_IRQHandler and
  * dispatches to RGB_LED_MuxIsrTick(). NVIC priority 6 keeps it lower
  * than USART1 (priority 5) so we never delay PSDK RX.
  */
void wk_tmr7_init(void)
{
  crm_periph_clock_enable(CRM_TMR7_PERIPH_CLOCK, TRUE);

  tmr_base_init(TMR7, 23039, 4);   /* period=23039, prescaler=4 → 1 kHz */
  tmr_cnt_dir_set(TMR7, TMR_COUNT_UP);
  tmr_clock_source_div_set(TMR7, TMR_CLOCK_DIV1);

  /* Enable update (overflow) interrupt */
  tmr_interrupt_enable(TMR7, TMR_OVF_INT, TRUE);

  /* NVIC: priority 6 (lower than USART1 @ 5, higher than task tick) */
  nvic_irq_enable(TMR7_GLOBAL_IRQn, 6, 0);

  tmr_counter_enable(TMR7, TRUE);
}

static uint32_t brightness_to_ccr(uint8_t brightness)
{
  if (brightness == 0) return 0;
  if (brightness >= PWM_BRIGHTNESS_MAX) return PWM_ARR_VALUE;
  return (uint32_t)PWM_ARR_VALUE * brightness / PWM_BRIGHTNESS_MAX;
}

void wk_pwm_set_brightness_led1(uint8_t brightness)
{
  tmr_channel_value_set(TMR3, TMR_SELECT_CHANNEL_3, brightness_to_ccr(brightness));
}

void wk_pwm_set_brightness_led2(uint8_t brightness)
{
  tmr_channel_value_set(TMR3, TMR_SELECT_CHANNEL_4, brightness_to_ccr(brightness));
}

void wk_pwm_set_brightness_led3(uint8_t brightness)
{
  tmr_channel_value_set(TMR2, TMR_SELECT_CHANNEL_1, brightness_to_ccr(brightness));
}

void wk_pwm_set_brightness_led4(uint8_t brightness)
{
  tmr_channel_value_set(TMR2, TMR_SELECT_CHANNEL_2, brightness_to_ccr(brightness));
}

void wk_pwm_set_all_brightness(uint8_t brightness)
{
  wk_pwm_set_brightness_led1(brightness);
  wk_pwm_set_brightness_led2(brightness);
  wk_pwm_set_brightness_led3(brightness);
  wk_pwm_set_brightness_led4(brightness);
}

/* add user code end 1 */
