/*
 * led.c - RGB status LED (PA10/PA11/PA12, active-low)
 */

#include "led.h"
#include "at32f402_405_wk_config.h"

void LED_Init(void)
{
  /* Pins already configured as GPIO output in wk_gpio_config().
   * Default: all off (active-low -> set high). */
  gpio_bits_set(LED_R_GPIO_PORT, LED_R_PIN);
  gpio_bits_set(LED_G_GPIO_PORT, LED_G_PIN);
  gpio_bits_set(LED_B_GPIO_PORT, LED_B_PIN);
}

void LED_lightRed(void)
{
  gpio_bits_set(LED_G_GPIO_PORT, LED_G_PIN);
  gpio_bits_set(LED_B_GPIO_PORT, LED_B_PIN);
  gpio_bits_reset(LED_R_GPIO_PORT, LED_R_PIN);
}

void LED_lightGreen(void)
{
  gpio_bits_set(LED_R_GPIO_PORT, LED_R_PIN);
  gpio_bits_set(LED_B_GPIO_PORT, LED_B_PIN);
  gpio_bits_reset(LED_G_GPIO_PORT, LED_G_PIN);
}

void LED_lightBlue(void)
{
  gpio_bits_set(LED_R_GPIO_PORT, LED_R_PIN);
  gpio_bits_set(LED_G_GPIO_PORT, LED_G_PIN);
  gpio_bits_reset(LED_B_GPIO_PORT, LED_B_PIN);
}

void LED_Alarm(void)
{
}

void Led_ConnectStatus(void)
{
}

void Led_DisconnectStatus(void)
{
}
