/*
 * power_regulator.c
 *
 * HID set-voltage / power switch control via TPS7A4701 + POUT_EN/SW.
 */

#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "at32f402_405_wk_config.h"
#include "power_regulator.h"
#include "tps7a47.h"
#include "led.h"

static osMessageQueueId_t s_queue;
static uint16_t s_voltage_mv = 3000;
static bool s_power_on = false;

static const osMessageQueueAttr_t s_queue_attr = {
  .name = "PowerRegulatorQueue"
};

void power_regulator_switch_power_on(void)
{
  /* POUT_EN active-high enable (board default) */
  gpio_bits_set(POUT_EN_GPIO_PORT, POUT_EN_PIN);
  gpio_bits_reset(POUT_SW_GPIO_PORT, POUT_SW_PIN);

  LED_lightGreen();
  s_power_on = true;
}

void power_regulator_switch_power_off(void)
{
  gpio_bits_reset(POUT_EN_GPIO_PORT, POUT_EN_PIN);
  gpio_bits_set(POUT_SW_GPIO_PORT, POUT_SW_PIN);

  LED_lightBlue();
  s_power_on = false;
}

void power_regulator_set_voltage(uint16_t voltage)
{
  PowerRegulatorMsgTypeDef_t msg;

  s_voltage_mv = voltage;

  if (s_queue == NULL)
  {
    /* Early call before task ready: apply immediately */
    s_voltage_mv = TPS7A47_output_power(voltage);
    return;
  }

  msg.event = POWER_REGULATOR_SET_OUTPUT_VOLTAGE_EVENT;
  msg.buffer[0] = (uint8_t)(voltage >> 8);
  msg.buffer[1] = (uint8_t)(voltage & 0xFFU);
  (void)osMessageQueuePut(s_queue, &msg, 0, 0);
}

void power_regulator_task(void *pvParameters)
{
  PowerRegulatorMsgTypeDef_t msg;
  osStatus status;

  (void)pvParameters;

  TPS7A47_init();
  s_queue = osMessageQueueNew(8, sizeof(PowerRegulatorMsgTypeDef_t), &s_queue_attr);

  /* Default 3.0 V and enable output */
  s_voltage_mv = TPS7A47_output_power(3000);
  power_regulator_switch_power_on();
  printf("REGULATOR init %u mV, power=%u\r\n", s_voltage_mv, (unsigned)s_power_on);

  while (1)
  {
    status = osMessageQueueGet(s_queue, &msg, 0, 1000);
    if (status != osOK)
    {
      continue;
    }

    switch (msg.event)
    {
      case POWER_REGULATOR_SET_OUTPUT_VOLTAGE_EVENT:
      {
        uint16_t voltage = (uint16_t)(((uint16_t)msg.buffer[0] << 8) | msg.buffer[1]);
        s_voltage_mv = TPS7A47_output_power(voltage);
        printf("REGULATOR set %u mV (req %u)\r\n", s_voltage_mv, voltage);
        break;
      }

      case POWER_REGULATOR_SWITCH_POWER_OUT_EVENT:
        if (msg.buffer[0] != 0U)
        {
          power_regulator_switch_power_on();
          
        }
        else
        {
          power_regulator_switch_power_off();
          
        }
        printf("REGULATOR power %s\r\n", s_power_on ? "ON" : "OFF");
        break;

      default:
        break;
    }
  }
}
