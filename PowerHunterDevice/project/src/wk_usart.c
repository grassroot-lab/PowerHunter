/* add user code begin Header */
/**
  **************************************************************************
  * @file     wk_usart.c
  * @brief    work bench config program
  **************************************************************************
  * Copyright (c) 2025, Artery Technology, All rights reserved.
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
#include "wk_usart.h"

/* add user code begin 0 */

/* add user code end 0 */

/**
  * @brief  init usart5 function
  * @param  none
  * @retval none
  */
void wk_usart5_init(void)
{
  /* add user code begin usart5_init 0 */

  /* add user code end usart5_init 0 */

  gpio_init_type gpio_init_struct;
  gpio_default_para_init(&gpio_init_struct);

  /* add user code begin usart5_init 1 */

  /* add user code end usart5_init 1 */

  /* configure the TX pin */
  gpio_pin_mux_config(GPIOB, GPIO_PINS_SOURCE3, GPIO_MUX_10);
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_MODERATE;
  gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
  gpio_init_struct.gpio_pins = GPIO_PINS_3;
  gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
  gpio_init(GPIOB, &gpio_init_struct);

  /* configure the RX pin */
  gpio_pin_mux_config(GPIOB, GPIO_PINS_SOURCE4, GPIO_MUX_10);
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_MODERATE;
  gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
  gpio_init_struct.gpio_pins = GPIO_PINS_4;
  gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
  gpio_init(GPIOB, &gpio_init_struct);

  /* configure param */
  usart_init(USART5, 460800, USART_DATA_8BITS, USART_STOP_1_BIT);
  usart_transmitter_enable(USART5, TRUE);
  usart_receiver_enable(USART5, TRUE);
  usart_parity_selection_config(USART5, USART_PARITY_NONE);

  usart_hardware_flow_control_set(USART5, USART_HARDWARE_FLOW_NONE);

  /* add user code begin usart5_init 2 */

  /* add user code end usart5_init 2 */
  
  usart_enable(USART5, TRUE);
  
  /* add user code begin usart5_init 3 */

  /* add user code end usart5_init 3 */
}

/* add user code begin 1 */

/**
  * @brief  retarget printf / newlib _write to USART5 (PB3 TX / PB4 RX)
  */
int __io_putchar(int ch)
{
  if (ch == '\n')
  {
    while (usart_flag_get(USART5, USART_TDBE_FLAG) == RESET)
    {
    }
    usart_data_transmit(USART5, (uint16_t)'\r');
  }

  while (usart_flag_get(USART5, USART_TDBE_FLAG) == RESET)
  {
  }
  usart_data_transmit(USART5, (uint16_t)ch);

  return ch;
}

int fputc(int ch, FILE *f)
{
  (void)f;
  return __io_putchar(ch);
}

/* add user code end 1 */
