/*
 * power_monitor.h
 */

#ifndef USER_POWER_MONITOR_H_
#define USER_POWER_MONITOR_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

void power_monitor_task(void *pvParameters);
void power_monitor_print(void);
void power_monitor_alarm1_isr(void); /* ALARM_1: CS1 over-limit → CS2 */
void power_monitor_alarm2_isr(void); /* ALARM_2: CS2 under-limit → CS1 */

void power_monitor_stream_start(void);
void power_monitor_stream_stop(void);
void power_monitor_set_interval(uint8_t interval_ms);

#ifdef __cplusplus
}
#endif

#endif /* USER_POWER_MONITOR_H_ */
