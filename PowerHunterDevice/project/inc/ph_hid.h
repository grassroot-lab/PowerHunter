/*
 * ph_hid.h - PowerHunter USB HID protocol
 *
 * Artery Custom HID (unchanged descriptor):
 *   Report ID = 0xF0, REPORT_COUNT = 63
 *   Wire report = [0xF0] + 63 bytes  (Windows length 64)
 *
 * Upload payload after stripping 0xF0:
 *   'p' + N + interval + time(9) + reserved(4) + samples[5]*8
 *   samples start at offset 16 (PowerWatcher/DevTP.py)
 *   5 samples fit in 63-byte payload (6 samples would need 64)
 */

#ifndef PH_HID_H_
#define PH_HID_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define PH_HID_REPORT_ID             0xF0U
#define PH_HID_WIRE_SIZE             64U
#define PH_HID_PAYLOAD_MAX           63U
#define PH_HID_RX_BUF_SIZE           64U
#define PH_HID_HEADER_SIZE           16U
#define PH_HID_SAMPLE_PER_PACKET     5U

#define PH_HID_CMD_START             'S'
#define PH_HID_CMD_END               'E'
#define PH_HID_CMD_MODE              'G'
#define PH_HID_CMD_SET_VOLTAGE       'H'
#define PH_HID_CMD_SET_INTERVAL      'I'
#define PH_HID_CMD_UPLOAD            'p'

typedef struct __attribute__((packed))
{
  uint16_t year;
  uint8_t  month;
  uint8_t  day;
  uint8_t  hour;
  uint8_t  minute;
  uint8_t  second;
  uint16_t msec;
} ph_hid_time_t;

typedef struct __attribute__((packed))
{
  float current; /* PC: value / 1000 -> mA  (send as uA) */
  float voltage; /* PC: value / 1000 -> V   (send as mV) */
} ph_hid_sample_t;

typedef struct __attribute__((packed))
{
  uint8_t         command;
  uint8_t         quantity;
  uint8_t         interval;
  ph_hid_time_t   time;
  uint8_t         reserved[4]; /* samples start at offset 16 */
  ph_hid_sample_t samples[PH_HID_SAMPLE_PER_PACKET];
} ph_hid_upload_t;

_Static_assert(sizeof(ph_hid_upload_t) == (PH_HID_HEADER_SIZE + PH_HID_SAMPLE_PER_PACKET * 8U),
               "upload payload size mismatch");
_Static_assert(sizeof(ph_hid_upload_t) <= PH_HID_PAYLOAD_MAX, "upload exceeds 0xF0 payload");

void     ph_hid_init(void);
void     ph_hid_rx_from_isr(const uint8_t *data, uint16_t len);
void     ph_hid_task(void);
bool     ph_hid_send(const uint8_t *data, uint16_t len);

bool     ph_hid_is_streaming(void);
uint8_t  ph_hid_get_interval_ms(void);
void     ph_hid_get_time(ph_hid_time_t *out);
void     ph_hid_advance_time_ms(uint32_t delta_ms);

#ifdef __cplusplus
}
#endif

#endif /* PH_HID_H_ */
