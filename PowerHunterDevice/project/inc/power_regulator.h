/*
 * power_regulator.h
 *
 *  Created on: Jul 9, 2023
 *      Author: user
 */
#ifndef USER_POWER_REGULATOR_H_
#define USER_POWER_REGULATOR_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "msgQueue.h"

typedef enum
{
    POWER_REGULATOR_INIT_EVENT = 0,
    POWER_REGULATOR_SWITCH_POWER_OUT_EVENT,
    POWER_REGULATOR_SET_OUTPUT_VOLTAGE_EVENT,

    POWER_REGULATOR_INVALID_EVENT,

} POWER_REGULATOR_Event_t;

typedef struct PowerRegulatorMsgTypeDef {
    POWER_REGULATOR_Event_t     event;    ///< event number of elements in the queue
    uint8_t                 buffer[8];    ///< size of an item
} PowerRegulatorMsgTypeDef_t;



void power_regulator_task(void * pvParameters);
void power_regulator_switch_power_on(void);
void power_regulator_switch_power_off(void);
void power_regulator_set_voltage(uint16_t voltage);

#ifdef __cplusplus
}
#endif

#endif /* USER_POWER_REGULATOR_H_ */
