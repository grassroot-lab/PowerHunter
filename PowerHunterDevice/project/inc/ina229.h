/*
 * ina229.h - INA229 SPI driver for AT32F405 (SPI3 + GPIO CS)
 */

#ifndef INA229_H_
#define INA229_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "at32f402_405_wk_config.h"

/* Register addresses */
#define INA229_REG_CONFIG         0x00U
#define INA229_REG_ADC_CONFIG     0x01U
#define INA229_REG_SHUNT_CAL      0x02U
#define INA229_REG_VSHUNT         0x04U
#define INA229_REG_VBUS           0x05U
#define INA229_REG_DIETEMP        0x06U
#define INA229_REG_CURRENT        0x07U
#define INA229_REG_POWER          0x08U
#define INA229_REG_DIAG_ALRT      0x0BU
#define INA229_REG_SOVL           0x0CU
#define INA229_REG_SUVL           0x0DU
#define INA229_REG_MANUFACTURER   0x3EU
#define INA229_REG_DEVICE_ID      0x3FU

/* ADC_CONFIG: continuous bus+shunt+temp, 1052us CT, AVG=4 */
#define INA229_ADC_CONFIG_DEFAULT 0xFB69U

/* CONFIG: ADCRANGE=0 (±163.84 mV), CONVDLY=0 */
#define INA229_CONFIG_DEFAULT     0x0000U

/* Expected manufacturer / die id */
#define INA229_MANUFACTURER_ID    0x5449U
#define INA229_DIE_ID             0x0229U

typedef struct
{
  gpio_type *cs_port;
  uint16_t   cs_pin;
  float      shunt_ohm;       /* shunt resistor (ohm) */
  float      current_lsb;     /* ampere / LSB after calibration */
  bool       adc_range_high;  /* false: ±163.84mV, true: ±40.96mV */
} ina229_t;

void     ina229_cs_idle(ina229_t *dev);
bool     ina229_init(ina229_t *dev);
uint16_t ina229_read_u16(ina229_t *dev, uint8_t reg);
uint32_t ina229_read_u24(ina229_t *dev, uint8_t reg);
void     ina229_write_u16(ina229_t *dev, uint8_t reg, uint16_t value);

uint16_t ina229_get_manufacturer(ina229_t *dev);
uint16_t ina229_get_die_id(ina229_t *dev);
bool     ina229_set_shunt_cal(ina229_t *dev, float max_current_a, float shunt_ohm);
/* Shunt over/under voltage alert (ALERT pin). Limits in amperes. */
bool     ina229_set_current_over_limit(ina229_t *dev, float limit_a);
bool     ina229_set_current_under_limit(ina229_t *dev, float limit_a);
void     ina229_clear_alert(ina229_t *dev);

/* Scaled readings */
float    ina229_get_bus_voltage_v(ina229_t *dev);
float    ina229_get_shunt_voltage_v(ina229_t *dev);
float    ina229_get_current_a(ina229_t *dev);
int32_t  ina229_get_bus_voltage_mv(ina229_t *dev);
int32_t  ina229_get_shunt_voltage_uv(ina229_t *dev);
int32_t  ina229_get_current_ua(ina229_t *dev);
void     ina229_debug_dump(ina229_t *dev);

#ifdef __cplusplus
}
#endif

#endif /* INA229_H_ */
