/*
 * tps7a47.c - TPS7A4701 ANY-OUT programmer
 *
 * Pin map (active-low / ground to add voltage):
 *   PA0 6P4V2 +6.4V
 *   PA1 6P4V1 +6.4V
 *   PA2 3P2V  +3.2V
 *   PA3 1P6V  +1.6V
 *   PA4 0P8V  +0.8V
 *   PA5 0P4V  +0.4V
 *   PA6 0P2V  +0.2V
 *   PA7 0P1V  +0.1V
 *
 * VOUT = 1.4 V + sum(active), 100 mV resolution
 */

#include "tps7a47.h"

typedef struct
{
  gpio_type *port;
  uint16_t   pin;
  uint16_t   weight_mv;
} tps7a47_bit_t;

/* LSB first: bit0 = 100 mV ... bit7 = second 6.4 V */
static const tps7a47_bit_t s_bits[8] = {
  { TPS7A47_0P1V_GPIO_PORT,  TPS7A47_0P1V_GPIO_PIN,  100U  },
  { TPS7A47_0P2V_GPIO_PORT,  TPS7A47_0P2V_GPIO_PIN,  200U  },
  { TPS7A47_0P4V_GPIO_PORT,  TPS7A47_0P4V_GPIO_PIN,  400U  },
  { TPS7A47_0P8V_GPIO_PORT,  TPS7A47_0P8V_GPIO_PIN,  800U  },
  { TPS7A47_1P6V_GPIO_PORT,  TPS7A47_1P6V_GPIO_PIN,  1600U },
  { TPS7A47_3P2V_GPIO_PORT,  TPS7A47_3P2V_GPIO_PIN,  3200U },
  { TPS7A47_6P4V1_GPIO_PORT, TPS7A47_6P4V1_GPIO_PIN, 6400U },
  { TPS7A47_6P4V2_GPIO_PORT, TPS7A47_6P4V2_GPIO_PIN, 6400U },
};

static void tps7a47_pin_float(gpio_type *port, uint16_t pin)
{
  gpio_init_type gpio_init_struct;

  gpio_default_para_init(&gpio_init_struct);
  gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
  gpio_init_struct.gpio_pins = pin;
  gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
  gpio_init(port, &gpio_init_struct);
}

static void tps7a47_pin_drive_low(gpio_type *port, uint16_t pin)
{
  gpio_init_type gpio_init_struct;

  gpio_default_para_init(&gpio_init_struct);
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_MODERATE;
  gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_mode = GPIO_MODE_OUTPUT;
  gpio_init_struct.gpio_pins = pin;
  gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
  gpio_init(port, &gpio_init_struct);
  gpio_bits_reset(port, pin);
}

static void tps7a47_pin_set_active(uint8_t index, bool active)
{
  const tps7a47_bit_t *b = &s_bits[index];

  if (active)
  {
    tps7a47_pin_drive_low(b->port, b->pin);
  }
  else
  {
    tps7a47_pin_float(b->port, b->pin);
  }
}

void TPS7A47_init(void)
{
  uint8_t i;

  /* Default: all ANY-OUT pins floating -> VOUT = VREF = 1.4 V */
  for (i = 0; i < 8U; i++)
  {
    tps7a47_pin_float(s_bits[i].port, s_bits[i].pin);
  }
}

uint16_t TPS7A47_output_power(uint16_t voltage_mv)
{
  uint16_t target;
  uint16_t additive;
  uint16_t applied;
  uint8_t i;

  /* Clamp to datasheet range */
  if (voltage_mv < TPS7A47_VOUT_MIN_MV)
  {
    target = TPS7A47_VOUT_MIN_MV;
  }
  else if (voltage_mv > TPS7A47_VOUT_MAX_MV)
  {
    target = TPS7A47_VOUT_MAX_MV;
  }
  else
  {
    target = voltage_mv;
  }

  /* Round to nearest 100 mV */
  target = (uint16_t)(((uint32_t)target + (TPS7A47_STEP_MV / 2U)) / TPS7A47_STEP_MV);
  target = (uint16_t)(target * TPS7A47_STEP_MV);
  if (target < TPS7A47_VOUT_MIN_MV)
  {
    target = TPS7A47_VOUT_MIN_MV;
  }
  if (target > TPS7A47_VOUT_MAX_MV)
  {
    target = TPS7A47_VOUT_MAX_MV;
  }

  additive = (uint16_t)(target - TPS7A47_VREF_MV);

  /*
   * ANY-OUT weights are binary for 0.1..3.2 V, but there are TWO +6.4 V pins.
   * Do not treat bit7 as +12.8 V.
   */
  {
    uint16_t n_hi = (uint16_t)(additive / 6400U);
    uint16_t rem = (uint16_t)(additive % 6400U);
    uint16_t code_lo = (uint16_t)(rem / TPS7A47_STEP_MV); /* bits 0..5 */

    if (n_hi > 2U)
    {
      n_hi = 2U;
    }

    for (i = 0; i < 6U; i++)
    {
      tps7a47_pin_set_active(i, ((code_lo >> i) & 0x01U) != 0U);
    }
    tps7a47_pin_set_active(6, n_hi >= 1U); /* 6P4V1 */
    tps7a47_pin_set_active(7, n_hi >= 2U); /* 6P4V2 */

    applied = (uint16_t)(TPS7A47_VREF_MV + (n_hi * 6400U) + (code_lo * TPS7A47_STEP_MV));
  }

  return applied;
}
