/*
 * tps7a47.h - TPS7A4701 ANY-OUT GPIO programmer (PA0..PA7)
 *
 * VOUT = 1.4 V + sum(active pins), 100 mV steps, range 1.4 V .. 20.5 V
 * Active = pin driven LOW; Inactive = pin high-Z (floating input)
 */

#ifndef USER_TPS7A47_H_
#define USER_TPS7A47_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "at32f402_405_wk_config.h"

#define TPS7A47_6P4V2_GPIO_PIN          GPIO_PINS_0
#define TPS7A47_6P4V2_GPIO_PORT         GPIOA
#define TPS7A47_6P4V1_GPIO_PIN          GPIO_PINS_1
#define TPS7A47_6P4V1_GPIO_PORT         GPIOA
#define TPS7A47_3P2V_GPIO_PIN           GPIO_PINS_2
#define TPS7A47_3P2V_GPIO_PORT          GPIOA
#define TPS7A47_1P6V_GPIO_PIN           GPIO_PINS_3
#define TPS7A47_1P6V_GPIO_PORT          GPIOA
#define TPS7A47_0P8V_GPIO_PIN           GPIO_PINS_4
#define TPS7A47_0P8V_GPIO_PORT          GPIOA
#define TPS7A47_0P4V_GPIO_PIN           GPIO_PINS_5
#define TPS7A47_0P4V_GPIO_PORT          GPIOA
#define TPS7A47_0P2V_GPIO_PIN           GPIO_PINS_6
#define TPS7A47_0P2V_GPIO_PORT          GPIOA
#define TPS7A47_0P1V_GPIO_PIN           GPIO_PINS_7
#define TPS7A47_0P1V_GPIO_PORT          GPIOA

#define TPS7A47_ALL_PINS  (TPS7A47_6P4V2_GPIO_PIN | TPS7A47_6P4V1_GPIO_PIN | \
                           TPS7A47_3P2V_GPIO_PIN  | TPS7A47_1P6V_GPIO_PIN  | \
                           TPS7A47_0P8V_GPIO_PIN  | TPS7A47_0P4V_GPIO_PIN  | \
                           TPS7A47_0P2V_GPIO_PIN  | TPS7A47_0P1V_GPIO_PIN)

#define TPS7A47_VREF_MV                 1400U
#define TPS7A47_STEP_MV                 100U
#define TPS7A47_VOUT_MIN_MV             TPS7A47_VREF_MV
#define TPS7A47_VOUT_MAX_MV             20500U

void     TPS7A47_init(void);
uint16_t TPS7A47_output_power(uint16_t voltage_mv); /* returns applied mV */

#ifdef __cplusplus
}
#endif

#endif /* USER_TPS7A47_H_ */
