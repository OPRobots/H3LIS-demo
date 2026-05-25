#include "h3lis.h"

#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/spi.h>
#include <math.h>

#define H3LIS_DT_S 0.001f // 1 ms en segundos

typedef struct {
  int16_t x, y, z;
} h3lis_raw_t;

typedef struct {
  float ax, ay, az;
  float a_centripetal;
  float omega_rad_s;
  float rpm;
  float angle_rad;
  float angle_deg;
} h3lis_data_t;

static h3lis_data_t h3lis_data;

static void h3lis_cs_select(void) {
  gpio_clear(GPIOA, GPIO0);
}
static void h3lis_cs_deselect(void) {
  gpio_set(GPIOA, GPIO0);
}

static inline uint8_t h3lis_spi_byte(uint8_t value) {
  return (uint8_t)spi_xfer(SPI1, value);
}

static uint8_t h3lis_read_reg(uint8_t reg) {
  uint8_t value;
  h3lis_cs_select();
  h3lis_spi_byte(H3LIS_SPI_READ | (reg & 0x3F));
  value = h3lis_spi_byte(0x00);
  h3lis_cs_deselect();
  return value;
}

static void h3lis_write_reg(uint8_t reg, uint8_t value) {
  h3lis_cs_select();
  h3lis_spi_byte(reg & 0x3F);
  h3lis_spi_byte(value);
  h3lis_cs_deselect();
}

static void h3lis_read_burst(uint8_t start_reg, uint8_t *buf, uint8_t len) {
  h3lis_cs_select();
  h3lis_spi_byte(H3LIS_SPI_READ | H3LIS_SPI_MULTI | (start_reg & 0x3F));
  for (uint8_t i = 0; i < len; i++) {
    buf[i] = h3lis_spi_byte(0x00);
  }
  h3lis_cs_deselect();
}

uint8_t h3lis_who_am_i(void) {
  return h3lis_read_reg(H3LIS_WHO_AM_I);
}

float h3lis_get_ax(void) {
  return h3lis_data.ax;
}

float h3lis_get_ay(void) {
  return h3lis_data.ay;
}

float h3lis_get_az(void) {
  return h3lis_data.az;
}

float h3lis_get_a_centripetal(void) {
  return h3lis_data.a_centripetal;
}

float h3lis_get_rpm(void) {
  return h3lis_data.rpm;
}

float h3lis_get_angle_deg(void) {
  return h3lis_data.angle_deg;
}

bool h3lis_init(void) {
  if (h3lis_who_am_i() != H3LIS_DEVICE_ID) {
    return false;
  }

  h3lis_write_reg(H3LIS_CTRL_REG1, H3LIS_CR1_NORMAL_1000HZ_XYZ);
  h3lis_write_reg(H3LIS_CTRL_REG4, H3LIS_CR4_BDU_FS400G);

  return true;
}

static void h3lis_read_raw(h3lis_raw_t *out) {
  uint8_t buf[6];
  h3lis_read_burst(H3LIS_OUT_X_L, buf, 6);
  out->x = (int16_t)((uint16_t)buf[1] << 8 | buf[0]);
  out->y = (int16_t)((uint16_t)buf[3] << 8 | buf[2]);
  out->z = (int16_t)((uint16_t)buf[5] << 8 | buf[4]);
}

void h3lis_update(void) {
  h3lis_raw_t raw;
  h3lis_read_raw(&raw);

  h3lis_data.ax = (float)raw.x * H3LIS_SENS_400G;
  h3lis_data.ay = (float)raw.y * H3LIS_SENS_400G;
  h3lis_data.az = (float)raw.z * H3LIS_SENS_400G;

  float a_xy_g = sqrtf(h3lis_data.ax * h3lis_data.ax + h3lis_data.ay * h3lis_data.ay);
  float a_xy_ms2 = a_xy_g * MPU_G_MS2;

  h3lis_data.a_centripetal = a_xy_g;
  if (a_xy_ms2 < MPU_A_MIN_MS2) {
    h3lis_data.omega_rad_s = 0.0f;
    h3lis_data.rpm = 0.0f;
  } else {
    h3lis_data.omega_rad_s = sqrtf(a_xy_ms2 / MPU_SENSOR_OFFSET_M);
    h3lis_data.rpm = h3lis_data.omega_rad_s * (60.0f / (2.0f * PI));
  }

  h3lis_data.angle_rad += h3lis_data.omega_rad_s * H3LIS_DT_S;

  while (h3lis_data.angle_rad >= 2.0f * PI) {
    h3lis_data.angle_rad -= 2.0f * PI;
  }
  while (h3lis_data.angle_rad < 0.0f) {
    h3lis_data.angle_rad += 2.0f * PI;
  }

  h3lis_data.angle_deg = h3lis_data.angle_rad * (180.0f / PI);
}
