/*
 * ina229.c - INA229 SPI driver for AT32F405 (SPI3 + GPIO CS)
 *
 * Frame format (datasheet):
 *   addr byte = (reg << 2) | R/W   (1=read, 0=write)
 *   SPI mode 1 (CPOL=0, CPHA=1), MSB first
 */

#include "ina229.h"

#define INA229_SPI                 SPI3
#define INA229_SPI_TIMEOUT         10000U

static uint8_t ina229_spi_xfer(uint8_t tx)
{
  uint32_t timeout = INA229_SPI_TIMEOUT;

  while (spi_i2s_flag_get(INA229_SPI, SPI_I2S_TDBE_FLAG) == RESET)
  {
    if (--timeout == 0U)
    {
      return 0xFFU;
    }
  }
  spi_i2s_data_transmit(INA229_SPI, tx);

  timeout = INA229_SPI_TIMEOUT;
  while (spi_i2s_flag_get(INA229_SPI, SPI_I2S_RDBF_FLAG) == RESET)
  {
    if (--timeout == 0U)
    {
      return 0xFFU;
    }
  }
  return (uint8_t)spi_i2s_data_receive(INA229_SPI);
}

static void ina229_spi_flush_rx(void)
{
  while (spi_i2s_flag_get(INA229_SPI, SPI_I2S_RDBF_FLAG) != RESET)
  {
    (void)spi_i2s_data_receive(INA229_SPI);
  }
}

static void ina229_cs_delay(void)
{
  /* Short CS setup/hold delay before/after clocks */
  for (volatile uint32_t i = 0; i < 50U; i++)
  {
  }
}

static void ina229_cs_low(ina229_t *dev)
{
  gpio_bits_reset(dev->cs_port, dev->cs_pin);
  ina229_cs_delay();
}

static void ina229_cs_high(ina229_t *dev)
{
  ina229_cs_delay();
  gpio_bits_set(dev->cs_port, dev->cs_pin);
}

void ina229_cs_idle(ina229_t *dev)
{
  ina229_cs_high(dev);
}

uint16_t ina229_read_u16(ina229_t *dev, uint8_t reg)
{
  uint8_t addr = (uint8_t)((reg << 2) | 0x01U);
  uint16_t value;

  ina229_spi_flush_rx();
  ina229_cs_low(dev);
  (void)ina229_spi_xfer(addr);                 /* discard address phase */
  value  = (uint16_t)ina229_spi_xfer(0x00U) << 8;
  value |= ina229_spi_xfer(0x00U);
  ina229_cs_high(dev);

  return value;
}

uint32_t ina229_read_u24(ina229_t *dev, uint8_t reg)
{
  uint8_t addr = (uint8_t)((reg << 2) | 0x01U);
  uint32_t value;

  ina229_spi_flush_rx();
  ina229_cs_low(dev);
  (void)ina229_spi_xfer(addr);
  value  = (uint32_t)ina229_spi_xfer(0x00U) << 16;
  value |= (uint32_t)ina229_spi_xfer(0x00U) << 8;
  value |= ina229_spi_xfer(0x00U);
  ina229_cs_high(dev);

  return value;
}

void ina229_write_u16(ina229_t *dev, uint8_t reg, uint16_t value)
{
  uint8_t addr = (uint8_t)(reg << 2);

  ina229_spi_flush_rx();
  ina229_cs_low(dev);
  (void)ina229_spi_xfer(addr);
  (void)ina229_spi_xfer((uint8_t)(value >> 8));
  (void)ina229_spi_xfer((uint8_t)(value & 0xFFU));
  ina229_cs_high(dev);
}

uint16_t ina229_get_manufacturer(ina229_t *dev)
{
  return ina229_read_u16(dev, INA229_REG_MANUFACTURER);
}

uint16_t ina229_get_die_id(ina229_t *dev)
{
  return (uint16_t)((ina229_read_u16(dev, INA229_REG_DEVICE_ID) >> 4) & 0x0FFFU);
}

bool ina229_set_shunt_cal(ina229_t *dev, float max_current_a, float shunt_ohm)
{
  float current_lsb;
  float shunt_cal;
  uint16_t shunt_cal_u16;

  if ((max_current_a <= 0.0f) || (shunt_ohm < 0.0001f))
  {
    return false;
  }

  current_lsb = max_current_a / 524288.0f; /* 2^19 */
  /* SHUNT_CAL = 13107.2e6 * CURRENT_LSB * RSHUNT  (ADCRANGE=0) */
  shunt_cal = 13107200000.0f * current_lsb * shunt_ohm;
  if (dev->adc_range_high)
  {
    shunt_cal *= 4.0f;
  }

  if ((shunt_cal < 1.0f) || (shunt_cal > 65535.0f))
  {
    return false;
  }

  shunt_cal_u16 = (uint16_t)(shunt_cal + 0.5f);
  ina229_write_u16(dev, INA229_REG_SHUNT_CAL, shunt_cal_u16);

  dev->shunt_ohm = shunt_ohm;
  dev->current_lsb = current_lsb;
  return true;
}

bool ina229_init(ina229_t *dev)
{
  uint16_t die_id;
  uint16_t cfg;
  uint16_t adc_cfg;

  if ((dev == 0) || (dev->cs_port == 0))
  {
    return false;
  }

  ina229_cs_high(dev);

  /* Soft reset and wait for it to complete */
  ina229_write_u16(dev, INA229_REG_CONFIG, 0x8000U);
  for (volatile uint32_t i = 0; i < 200000U; i++)
  {
  }

  ina229_write_u16(dev, INA229_REG_CONFIG, INA229_CONFIG_DEFAULT);
  ina229_write_u16(dev, INA229_REG_ADC_CONFIG, INA229_ADC_CONFIG_DEFAULT);

  /* Verify ADC is in continuous bus+shunt+temp mode */
  cfg = ina229_read_u16(dev, INA229_REG_CONFIG);
  adc_cfg = ina229_read_u16(dev, INA229_REG_ADC_CONFIG);
  if ((adc_cfg & 0xF000U) != 0xF000U)
  {
    ina229_write_u16(dev, INA229_REG_ADC_CONFIG, INA229_ADC_CONFIG_DEFAULT);
    adc_cfg = ina229_read_u16(dev, INA229_REG_ADC_CONFIG);
  }

  die_id = ina229_get_die_id(dev);
  if (die_id != INA229_DIE_ID)
  {
    return false;
  }

  if (dev->shunt_ohm <= 0.0f)
  {
    dev->shunt_ohm = 0.16f;
  }

  /* Scale CURRENT_LSB to shunt full-scale (±163.84 mV or ±40.96 mV) */
  {
    float vmax = dev->adc_range_high ? 0.04096f : 0.16384f;
    float max_current_a = (0.9f * vmax) / dev->shunt_ohm;
    if (!ina229_set_shunt_cal(dev, max_current_a, dev->shunt_ohm))
    {
      ina229_write_u16(dev, INA229_REG_SHUNT_CAL, 0x1000U);
      dev->current_lsb = 0x1000U / (13107200000.0f * dev->shunt_ohm);
    }
  }

  /* Allow first conversions to finish */
  for (volatile uint32_t i = 0; i < 200000U; i++)
  {
  }

  (void)cfg;
  (void)adc_cfg;
  return true;
}

bool ina229_set_current_over_limit(ina229_t *dev, float limit_a)
{
  float vshunt;
  float lsb;
  int32_t code;

  if ((dev == 0) || (dev->shunt_ohm <= 0.0f))
  {
    return false;
  }

  /* SOVL LSB: 5 uV (ADCRANGE=0) or 1.25 uV (ADCRANGE=1) */
  lsb = dev->adc_range_high ? 1.25e-6f : 5.0e-6f;
  vshunt = limit_a * dev->shunt_ohm;
  code = (int32_t)(vshunt / lsb);
  if (code > 32767)
  {
    code = 32767;
  }
  if (code < -32768)
  {
    code = -32768;
  }

  ina229_write_u16(dev, INA229_REG_SOVL, (uint16_t)code);
  /* SLOWALERT: compare averaged value to reduce chatter */
  {
    uint16_t diag = ina229_read_u16(dev, INA229_REG_DIAG_ALRT);
    diag |= (1U << 13); /* SLOWALERT */
    ina229_write_u16(dev, INA229_REG_DIAG_ALRT, diag);
  }
  return true;
}

bool ina229_set_current_under_limit(ina229_t *dev, float limit_a)
{
  float vshunt;
  float lsb;
  int32_t code;

  if ((dev == 0) || (dev->shunt_ohm <= 0.0f))
  {
    return false;
  }

  lsb = dev->adc_range_high ? 1.25e-6f : 5.0e-6f;
  /* Under-limit uses positive threshold magnitude for |I| < limit */
  vshunt = limit_a * dev->shunt_ohm;
  if (vshunt < 0.0f)
  {
    vshunt = -vshunt;
  }
  code = (int32_t)(vshunt / lsb);
  if (code > 32767)
  {
    code = 32767;
  }

  ina229_write_u16(dev, INA229_REG_SUVL, (uint16_t)code);
  {
    uint16_t diag = ina229_read_u16(dev, INA229_REG_DIAG_ALRT);
    diag |= (1U << 13); /* SLOWALERT */
    ina229_write_u16(dev, INA229_REG_DIAG_ALRT, diag);
  }
  return true;
}

void ina229_clear_alert(ina229_t *dev)
{
  if (dev != 0)
  {
    (void)ina229_read_u16(dev, INA229_REG_DIAG_ALRT);
  }
}

float ina229_get_bus_voltage_v(ina229_t *dev)
{
  /* 20-bit value left-aligned in 24-bit register, LSB = 195.3125 uV */
  int32_t raw = (int32_t)(ina229_read_u24(dev, INA229_REG_VBUS) >> 4);
  return (float)raw * 195.3125e-6f;
}

float ina229_get_shunt_voltage_v(ina229_t *dev)
{
  float shunt_lsb = dev->adc_range_high ? 78.125e-9f : 312.5e-9f;
  int32_t raw = (int32_t)(ina229_read_u24(dev, INA229_REG_VSHUNT) >> 4);

  if (raw & 0x00080000)
  {
    raw |= (int32_t)0xFFF00000;
  }
  return (float)raw * shunt_lsb;
}

float ina229_get_current_a(ina229_t *dev)
{
  int32_t raw = (int32_t)(ina229_read_u24(dev, INA229_REG_CURRENT) >> 4);

  if (raw & 0x00080000)
  {
    raw |= (int32_t)0xFFF00000;
  }

  return (float)raw * dev->current_lsb;
}

int32_t ina229_get_bus_voltage_mv(ina229_t *dev)
{
  return (int32_t)(ina229_get_bus_voltage_v(dev) * 1000.0f);
}

int32_t ina229_get_shunt_voltage_uv(ina229_t *dev)
{
  return (int32_t)(ina229_get_shunt_voltage_v(dev) * 1.0e6f);
}

int32_t ina229_get_current_ua(ina229_t *dev)
{
  return (int32_t)(ina229_get_current_a(dev) * 1.0e6f);
}

void ina229_debug_dump(ina229_t *dev)
{
  uint16_t cfg = ina229_read_u16(dev, INA229_REG_CONFIG);
  uint16_t adc = ina229_read_u16(dev, INA229_REG_ADC_CONFIG);
  uint16_t cal = ina229_read_u16(dev, INA229_REG_SHUNT_CAL);
  uint32_t vbus = ina229_read_u24(dev, INA229_REG_VBUS);
  uint32_t vsh = ina229_read_u24(dev, INA229_REG_VSHUNT);
  uint32_t cur = ina229_read_u24(dev, INA229_REG_CURRENT);

  printf("INA229 CFG=0x%04X ADC=0x%04X CAL=0x%04X\r\n", cfg, adc, cal);
  printf("INA229 RAW VBUS=0x%06lX VSH=0x%06lX CUR=0x%06lX\r\n",
         (unsigned long)vbus, (unsigned long)vsh, (unsigned long)cur);
  printf("INA229 Vbus=%ld mV Vsh=%ld uV I=%ld uA\r\n",
         (long)ina229_get_bus_voltage_mv(dev),
         (long)ina229_get_shunt_voltage_uv(dev),
         (long)ina229_get_current_ua(dev));
}
