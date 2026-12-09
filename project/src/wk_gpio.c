/* add user code begin Header */
/**
  **************************************************************************
  * @file     wk_gpio.c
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
#include "wk_gpio.h"

/* add user code begin 0 */

/* add user code end 0 */

/**
  * @brief  init gpio_input/gpio_output/gpio_analog/eventout function.
  * @param  none
  * @retval none
  */
void wk_gpio_config(void)
{
  gpio_init_type gpio_init_struct;
  gpio_default_para_init(&gpio_init_struct);

  /* --- Soft I2C: PA0(SCL), PA1(SDA) open-drain with internal pull-up --- */
  crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);

  /* 先设置为高电平，确保I2C总线空闲 */
  gpio_bits_set(GPIOA, GPIO_PINS_0 | GPIO_PINS_1);

  /* 配置为开漏输出，启用内部上拉电阻 */
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
  gpio_init_struct.gpio_out_type       = GPIO_OUTPUT_OPEN_DRAIN;
  gpio_init_struct.gpio_mode           = GPIO_MODE_OUTPUT;
  gpio_init_struct.gpio_pull           = GPIO_PULL_UP;  /* 启用内部上拉电阻 */
  gpio_init_struct.gpio_pins           = GPIO_PINS_0 | GPIO_PINS_1;
  gpio_init(GPIOA, &gpio_init_struct);

  /* 再次确保初始状态为高电平（I2C总线空闲） */
  gpio_bits_set(GPIOA, GPIO_PINS_0 | GPIO_PINS_1);

  /* --- RGB LED GPIO output (PA2/PA3/PA4 for LED1, PA5/PA6/PA7 for LED2) --- */
  gpio_bits_reset(GPIOA, GPIO_PINS_2 | GPIO_PINS_3 | GPIO_PINS_4 |
                        GPIO_PINS_5 | GPIO_PINS_6 | GPIO_PINS_7);
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_MODERATE;
  gpio_init_struct.gpio_out_type       = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_mode           = GPIO_MODE_OUTPUT;
  gpio_init_struct.gpio_pull           = GPIO_PULL_NONE;
  gpio_init_struct.gpio_pins           = GPIO_PINS_2 | GPIO_PINS_3 | GPIO_PINS_4 |
                                         GPIO_PINS_5 | GPIO_PINS_6 | GPIO_PINS_7;
  gpio_init(GPIOA, &gpio_init_struct);

  /* --- RGB LED GPIO output (PB10-PB15) --- */
  crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);
  gpio_bits_reset(GPIOB, GPIO_PINS_10 | GPIO_PINS_11 | GPIO_PINS_12 |
                        GPIO_PINS_13 | GPIO_PINS_14 | GPIO_PINS_15);
  gpio_init_struct.gpio_pins = GPIO_PINS_10 | GPIO_PINS_11 | GPIO_PINS_12 |
                               GPIO_PINS_13 | GPIO_PINS_14 | GPIO_PINS_15;
  gpio_init(GPIOB, &gpio_init_struct);

  /* --- I2C reset pin PC15 --- */
  crm_periph_clock_enable(CRM_GPIOC_PERIPH_CLOCK, TRUE);
  gpio_init_struct.gpio_pins = GPIO_PINS_13 | GPIO_PINS_14 | GPIO_PINS_15;
  gpio_init(GPIOC, &gpio_init_struct);
  gpio_bits_set(GPIOC, GPIO_PINS_13 | GPIO_PINS_14 | GPIO_PINS_15);
}

/* add user code begin 1 */
void Set_PC13(int high) {
    if (high)
        gpio_bits_set(GPIOC,GPIO_PINS_13);
    else
        gpio_bits_reset(GPIOC,GPIO_PINS_13);
}

void Set_PC14(int high) {
    if (high)
        gpio_bits_set(GPIOC,GPIO_PINS_14);
    else
        gpio_bits_reset(GPIOC,GPIO_PINS_14);
}
/* add user code end 1 */
