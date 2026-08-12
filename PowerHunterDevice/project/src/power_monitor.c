/*
 * power_monitor.c
 *
 * Dual-range INA229:
 *   CS1 (6.8 Ω)  — high precision, small current
 *   CS2 (60 mΩ)  — wide range, large current
 *
 * Hysteresis:
 *   CS1 → CS2 when |I| >= 15 mA
 *   CS2 → CS1 when |I| <=  5 mA
 *
 * Hardware assist:
 *   ALARM_1 / SOVL @ 15 mA on CS1
 *   ALARM_2 / SUVL @  5 mA on CS2
 */

#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "at32f402_405_wk_config.h"
#include "ina229.h"
#include "power_monitor.h"
#include "ph_hid.h"
#include "clockapp_if.h"
#include "msgQueue.h"
#include "freertos_app.h"

#define INA229_CS1_SHUNT_OHM      6.8f
#define INA229_CS2_SHUNT_OHM      0.06f

#define CS_SWITCH_UP_UA           15000   /* 15 mA: CS1 → CS2 */
#define CS_SWITCH_DOWN_UA         5000    /*  5 mA: CS2 → CS1 */
#define CS_SWITCH_DEBOUNCE        3       /* consecutive samples */

static ina229_t g_ina229 = {
  .cs_port = INA229A_CS_1_GPIO_PORT,
  .cs_pin = INA229A_CS_1_PIN,
  .shunt_ohm = INA229_CS1_SHUNT_OHM,
  .current_lsb = 0.0f,
  .adc_range_high = false,
};

static int32_t g_voltage_mv = 0;
static int32_t g_current_ua = 0;
static bool g_sensor_ok = false;
static volatile uint8_t g_active_cs = 1;
static volatile bool g_switch_to_cs2_req = false;
static volatile bool g_switch_to_cs1_req = false;
static uint8_t g_up_debounce = 0;
static uint8_t g_down_debounce = 0;

static volatile bool g_streaming = false;
static uint8_t g_interval_ms = 1;

static int64_t g_sum_voltage_mv;
static int64_t g_sum_current_ua;
static uint32_t g_avg_count;
static uint16_t g_pack_index;
static ph_hid_upload_t g_upload;

void power_monitor_stream_start(void)
{
  g_streaming = true;
  g_sum_voltage_mv = 0;
  g_sum_current_ua = 0;
  g_avg_count = 0;
  g_pack_index = 0;
  memset(&g_upload, 0, sizeof(g_upload));
}

void power_monitor_stream_stop(void)
{
  g_streaming = false;
  g_sum_voltage_mv = 0;
  g_sum_current_ua = 0;
  g_avg_count = 0;
  g_pack_index = 0;
}

void power_monitor_set_interval(uint8_t interval_ms)
{
  g_interval_ms = (interval_ms == 0U) ? 1U : interval_ms;
}

static void power_monitor_deselect_all_cs(void)
{
  gpio_bits_set(INA229A_CS_1_GPIO_PORT, INA229A_CS_1_PIN);
  gpio_bits_set(INA229A_CS_2_GPIO_PORT, INA229A_CS_2_PIN);
}

static void power_monitor_reset_avg(void)
{
  g_sum_voltage_mv = 0;
  g_sum_current_ua = 0;
  g_avg_count = 0;
  g_pack_index = 0;
  g_up_debounce = 0;
  g_down_debounce = 0;
}

void power_monitor_alarm1_isr(void)
{
  BaseType_t woken = pdFALSE;

  /* Fast path: release CS1 immediately on over-limit alert */
  gpio_bits_set(INA229A_CS_1_GPIO_PORT, INA229A_CS_1_PIN);
  g_switch_to_cs2_req = true;

  if (PowerMonitorTask_Handler != NULL)
  {
    vTaskNotifyGiveFromISR(PowerMonitorTask_Handler, &woken);
    portYIELD_FROM_ISR(woken);
  }
}

void power_monitor_alarm2_isr(void)
{
  BaseType_t woken = pdFALSE;

  /* Fast path: release CS2 on under-limit alert */
  gpio_bits_set(INA229A_CS_2_GPIO_PORT, INA229A_CS_2_PIN);
  g_switch_to_cs1_req = true;

  if (PowerMonitorTask_Handler != NULL)
  {
    vTaskNotifyGiveFromISR(PowerMonitorTask_Handler, &woken);
    portYIELD_FROM_ISR(woken);
  }
}

static void power_monitor_switch_to_cs2(const char *reason)
{
  uint16_t mfg_id;
  uint16_t die_id;

  if (g_active_cs == 2U)
  {
    g_switch_to_cs2_req = false;
    return;
  }

  power_monitor_deselect_all_cs();

  g_ina229.cs_port = INA229A_CS_2_GPIO_PORT;
  g_ina229.cs_pin = INA229A_CS_2_PIN;
  g_ina229.shunt_ohm = INA229_CS2_SHUNT_OHM;
  g_ina229.current_lsb = 0.0f;

  g_sensor_ok = ina229_init(&g_ina229);
  if (g_sensor_ok)
  {
    (void)ina229_set_current_under_limit(&g_ina229, (float)CS_SWITCH_DOWN_UA / 1.0e6f);
    ina229_clear_alert(&g_ina229);
  }

  mfg_id = ina229_get_manufacturer(&g_ina229);
  die_id = ina229_get_die_id(&g_ina229);

  g_active_cs = 2U;
  g_switch_to_cs2_req = false;
  g_switch_to_cs1_req = false;
  power_monitor_reset_avg();

  printf("INA229 CS1->CS2 (%s) %s MFG=0x%04X DIE=0x%04X R=%.3f\r\n",
         reason,
         g_sensor_ok ? "OK" : "FAIL",
         mfg_id,
         die_id,
         (double)g_ina229.shunt_ohm);
}

static void power_monitor_switch_to_cs1(const char *reason)
{
  uint16_t mfg_id;
  uint16_t die_id;

  if (g_active_cs == 1U)
  {
    g_switch_to_cs1_req = false;
    return;
  }

  power_monitor_deselect_all_cs();

  g_ina229.cs_port = INA229A_CS_1_GPIO_PORT;
  g_ina229.cs_pin = INA229A_CS_1_PIN;
  g_ina229.shunt_ohm = INA229_CS1_SHUNT_OHM;
  g_ina229.current_lsb = 0.0f;

  g_sensor_ok = ina229_init(&g_ina229);
  if (g_sensor_ok)
  {
    (void)ina229_set_current_over_limit(&g_ina229, (float)CS_SWITCH_UP_UA / 1.0e6f);
    ina229_clear_alert(&g_ina229);
  }

  mfg_id = ina229_get_manufacturer(&g_ina229);
  die_id = ina229_get_die_id(&g_ina229);

  g_active_cs = 1U;
  g_switch_to_cs1_req = false;
  g_switch_to_cs2_req = false;
  power_monitor_reset_avg();

  printf("INA229 CS2->CS1 (%s) %s MFG=0x%04X DIE=0x%04X R=%.3f\r\n",
         reason,
         g_sensor_ok ? "OK" : "FAIL",
         mfg_id,
         die_id,
         (double)g_ina229.shunt_ohm);
}

static void power_monitor_apply_hysteresis(int32_t current_ua)
{
  int32_t abs_ua = (current_ua >= 0) ? current_ua : -current_ua;

  if (g_active_cs == 1U)
  {
    g_down_debounce = 0;
    if (abs_ua >= (int32_t)CS_SWITCH_UP_UA)
    {
      if (++g_up_debounce >= CS_SWITCH_DEBOUNCE)
      {
        power_monitor_switch_to_cs2("i>=15mA");
      }
    }
    else
    {
      g_up_debounce = 0;
    }
  }
  else
  {
    g_up_debounce = 0;
    if (abs_ua <= (int32_t)CS_SWITCH_DOWN_UA)
    {
      if (++g_down_debounce >= CS_SWITCH_DEBOUNCE)
      {
        power_monitor_switch_to_cs1("i<=5mA");
      }
    }
    else
    {
      g_down_debounce = 0;
    }
  }
}

void power_monitor_print(void)
{
  printf("Vbus = %ld mV, I = %ld uA, stream=%u, CS=%u\r\n",
         (long)g_voltage_mv,
         (long)g_current_ua,
         (unsigned)g_streaming,
         (unsigned)g_active_cs);
}

static void power_monitor_push_sample(int32_t voltage_mv, int32_t current_ua)
{
  uint8_t interval = g_interval_ms;

  if (!g_streaming)
  {
    return;
  }

  g_sum_voltage_mv += voltage_mv;
  g_sum_current_ua += current_ua;
  g_avg_count++;

  if (g_avg_count < interval)
  {
    return;
  }

  if (g_pack_index == 0U)
  {
    g_upload.command = PH_HID_CMD_UPLOAD;
    g_upload.quantity = PH_HID_SAMPLE_PER_PACKET;
    g_upload.interval = interval;
    memset(g_upload.reserved, 0, sizeof(g_upload.reserved));
    ph_hid_get_time(&g_upload.time);
  }

  g_upload.samples[g_pack_index].current = (float)(g_sum_current_ua / (int64_t)interval);
  g_upload.samples[g_pack_index].voltage = (float)(g_sum_voltage_mv / (int64_t)interval);

  g_sum_voltage_mv = 0;
  g_sum_current_ua = 0;
  g_avg_count = 0;
  g_pack_index++;

  ph_hid_advance_time_ms(interval);

  if (g_pack_index >= PH_HID_SAMPLE_PER_PACKET)
  {
    uint8_t retry;
    g_pack_index = 0;
    for (retry = 0; retry < 5U; retry++)
    {
      if (ph_hid_send((const uint8_t *)&g_upload, sizeof(g_upload)))
      {
        break;
      }
      vTaskDelay(1);
    }
  }
}

void power_monitor_task(void *pvParameters)
{
  (void)pvParameters;

  uint16_t die_id;
  uint16_t mfg_id;
  TickType_t last_print = 0;

  power_monitor_deselect_all_cs();
  vTaskDelay(pdMS_TO_TICKS(50));

  g_active_cs = 1U;
  g_sensor_ok = ina229_init(&g_ina229);
  mfg_id = ina229_get_manufacturer(&g_ina229);
  die_id = ina229_get_die_id(&g_ina229);

  if (!g_sensor_ok)
  {
    printf("INA229 CS1 fail MFG=0x%04X DIE=0x%04X, try CS2\r\n", mfg_id, die_id);
    power_monitor_switch_to_cs2("init-fail");
  }
  else
  {
    (void)ina229_set_current_over_limit(&g_ina229, (float)CS_SWITCH_UP_UA / 1.0e6f);
    ina229_clear_alert(&g_ina229);
    printf("INA229 init OK CS=1 R=%.3f ohm, up=%dmA down=%dmA\r\n",
           (double)g_ina229.shunt_ohm,
           CS_SWITCH_UP_UA / 1000,
           CS_SWITCH_DOWN_UA / 1000);
    printf("INA229 MFG=0x%04X DIE=0x%04X\r\n", mfg_id, die_id);
    ina229_debug_dump(&g_ina229);
  }

  last_print = xTaskGetTickCount();

  while (1)
  {
    (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1));

    if (g_switch_to_cs2_req && (g_active_cs == 1U))
    {
      power_monitor_switch_to_cs2("alarm1");
    }
    else if (g_switch_to_cs1_req && (g_active_cs == 2U))
    {
      power_monitor_switch_to_cs1("alarm2");
    }

    wvdClockApp_CrrntTmUpdtHandler();

    if (g_sensor_ok)
    {
      g_voltage_mv = ina229_get_bus_voltage_mv(&g_ina229);
      g_current_ua = ina229_get_current_ua(&g_ina229);
      power_monitor_apply_hysteresis(g_current_ua);
      power_monitor_push_sample(g_voltage_mv, g_current_ua);
    }

    if ((xTaskGetTickCount() - last_print) >= pdMS_TO_TICKS(1000))
    {
      last_print = xTaskGetTickCount();
      power_monitor_print();
    }
  }
}
