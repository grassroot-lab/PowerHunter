/*
 * ph_hid.c - PowerHunter USB HID RX/TX and PowerWatcher command handling
 */

#include <string.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "usb_app.h"
#include "custom_hid_class.h"
#include "usbd_core.h"
#include "ph_hid.h"
#include "power_monitor.h"
#include "power_regulator.h"
#include "clockapp_if.h"

extern otg_core_type otg_core_struct_hs;

#define PH_HID_RX_QUEUE_DEPTH  4

static QueueHandle_t s_rx_queue;
static volatile bool s_streaming;
static uint8_t s_interval_ms = 1;
static ph_hid_time_t s_time;
static uint8_t s_mode;

void ph_hid_init(void)
{
  s_rx_queue = xQueueCreate(PH_HID_RX_QUEUE_DEPTH, PH_HID_RX_BUF_SIZE);
  s_streaming = false;
  s_interval_ms = 1;
  memset(&s_time, 0, sizeof(s_time));
  s_mode = 0;
}

void ph_hid_rx_from_isr(const uint8_t *data, uint16_t len)
{
  uint8_t item[PH_HID_RX_BUF_SIZE];
  BaseType_t woken = pdFALSE;
  uint16_t copy_len;

  if ((s_rx_queue == NULL) || (data == NULL) || (len == 0U))
  {
    return;
  }

  memset(item, 0, sizeof(item));
  copy_len = (len > PH_HID_RX_BUF_SIZE) ? PH_HID_RX_BUF_SIZE : len;
  memcpy(item, data, copy_len);

  (void)xQueueSendFromISR(s_rx_queue, item, &woken);
  portYIELD_FROM_ISR(woken);
}

bool ph_hid_is_streaming(void)
{
  return s_streaming;
}

uint8_t ph_hid_get_interval_ms(void)
{
  return (s_interval_ms == 0U) ? 1U : s_interval_ms;
}

void ph_hid_get_time(ph_hid_time_t *out)
{
  if (out != NULL)
  {
    *out = s_time;
  }
}

void ph_hid_advance_time_ms(uint32_t delta_ms)
{
  uint32_t msec = (uint32_t)s_time.msec + delta_ms;

  while (msec >= 1000U)
  {
    msec -= 1000U;
    s_time.second++;
    if (s_time.second >= 60U)
    {
      s_time.second = 0;
      s_time.minute++;
      if (s_time.minute >= 60U)
      {
        s_time.minute = 0;
        s_time.hour++;
        if (s_time.hour >= 24U)
        {
          s_time.hour = 0;
        }
      }
    }
  }
  s_time.msec = (uint16_t)msec;
}

bool ph_hid_send(const uint8_t *data, uint16_t len)
{
  uint16_t copy_len;

  if ((data == NULL) || (len == 0U))
  {
    return false;
  }

  custom_hid_type *hid = (custom_hid_type *)otg_core_struct_hs.dev.class_handler->pdata;
  memset(hid->g_txhid_buff, 0, PH_HID_WIRE_SIZE);
  hid->g_txhid_buff[0] = PH_HID_REPORT_ID;
  copy_len = (len > PH_HID_PAYLOAD_MAX) ? PH_HID_PAYLOAD_MAX : len;
  memcpy(&hid->g_txhid_buff[1], data, copy_len);

  return (custom_hid_class_send_report(&otg_core_struct_hs.dev,
                                       hid->g_txhid_buff,
                                       PH_HID_WIRE_SIZE) == USB_OK);
}

static const uint8_t *ph_hid_payload(const uint8_t *buf)
{
  if ((buf[0] == PH_HID_REPORT_ID) || (buf[0] == 0x00U))
  {
    return &buf[1];
  }
  return buf;
}

static void ph_hid_handle_command(const uint8_t *raw)
{
  const uint8_t *cmd = ph_hid_payload(raw);

  switch (cmd[0])
  {
    case PH_HID_CMD_START:
    {
      /* Host sends year/ms big-endian; ClockApp uses native (LE) fields */
      ClockAppTime_ts t;
      t.uhYear = (uint16_t)(((uint16_t)cmd[1] << 8) | cmd[2]);
      t.ubMonth = cmd[3];
      t.ubDay = cmd[4];
      t.ubHour = cmd[5];
      t.ubMinute = cmd[6];
      t.ubSecond = cmd[7];
      t.uhMsec = (uint16_t)(((uint16_t)cmd[8] << 8) | cmd[9]);
      (void)apiClockApp_SetCurrentTime(&t);
      s_time.year = t.uhYear;
      s_time.month = t.ubMonth;
      s_time.day = t.ubDay;
      s_time.hour = t.ubHour;
      s_time.minute = t.ubMinute;
      s_time.second = t.ubSecond;
      s_time.msec = t.uhMsec;
      s_streaming = true;
      power_monitor_stream_start();
      printf("HID START %04u-%02u-%02u %02u:%02u:%02u.%03u\r\n",
             s_time.year, s_time.month, s_time.day,
             s_time.hour, s_time.minute, s_time.second, s_time.msec);
      break;
    }

    case PH_HID_CMD_END:
      s_streaming = false;
      power_monitor_stream_stop();
      printf("HID END\r\n");
      break;

    case PH_HID_CMD_SET_VOLTAGE:
    {
      uint16_t voltage_mv = (uint16_t)(((uint16_t)cmd[1] << 8) | cmd[2]);
      power_regulator_set_voltage(voltage_mv);
      printf("HID SET_V %u mV\r\n", voltage_mv);
      break;
    }

    case PH_HID_CMD_SET_INTERVAL:
      s_interval_ms = (cmd[1] == 0U) ? 1U : cmd[1];
      power_monitor_set_interval(s_interval_ms);
      printf("HID INTERVAL %u ms\r\n", s_interval_ms);
      break;

    case PH_HID_CMD_MODE:
      s_mode = cmd[1];
      printf("HID MODE %u\r\n", s_mode);
      if(cmd[1] == 1){
        power_regulator_switch_power_on();
      }
      else if(cmd[1] == 0){
        power_regulator_switch_power_off();
      }
      break;

    default:
      break;
  }
}

void ph_hid_task(void)
{
  uint8_t buf[PH_HID_RX_BUF_SIZE];

  if (s_rx_queue == NULL)
  {
    return;
  }

  while (xQueueReceive(s_rx_queue, buf, 0) == pdTRUE)
  {
    ph_hid_handle_command(buf);
  }
}
