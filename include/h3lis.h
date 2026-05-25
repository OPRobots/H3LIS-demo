#ifndef H3LIS_H
#define H3LIS_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"

#define H3LIS_WHO_AM_I 0x0F
#define H3LIS_CTRL_REG1 0x20  /* ODR, modo de potencia, ejes     */
#define H3LIS_CTRL_REG2 0x21  /* Filtro paso alto                */
#define H3LIS_CTRL_REG3 0x22  /* Interrupciones                  */
#define H3LIS_CTRL_REG4 0x23  /* BDU, full-scale, SIM            */
#define H3LIS_CTRL_REG5 0x24  /* Sleep-to-wake                   */
#define H3LIS_STATUS_REG 0x27 /* Estado de datos disponibles     */
#define H3LIS_OUT_X_L 0x28
#define H3LIS_OUT_X_H 0x29
#define H3LIS_OUT_Y_L 0x2A
#define H3LIS_OUT_Y_H 0x2B
#define H3LIS_OUT_Z_L 0x2C
#define H3LIS_OUT_Z_H 0x2D

#define H3LIS_DEVICE_ID 0x33
#define H3LIS_SPI_READ 0x80
#define H3LIS_SPI_MULTI 0x40

#define H3LIS_CR1_NORMAL_1000HZ_XYZ 0x3F

#define H3LIS_CR4_BDU_FS100G 0x80
#define H3LIS_CR4_BDU_FS200G 0xA0
#define H3LIS_CR4_BDU_FS400G 0xB0

#define H3LIS_SENS_100G (100.0f / 32768.0f)
#define H3LIS_SENS_200G (200.0f / 32768.0f)
#define H3LIS_SENS_400G (400.0f / 32768.0f)

#define MPU_SENSOR_OFFSET_M 0.010f
#define MPU_G_MS2 9.80665f
#define MPU_A_MIN_MS2 0.5f

bool h3lis_init(void);

uint8_t h3lis_who_am_i(void);

float h3lis_get_ax(void);
float h3lis_get_ay(void);
float h3lis_get_az(void);
float h3lis_get_a_centripetal(void);
float h3lis_get_rpm(void);
float h3lis_get_angle_deg(void);

void h3lis_update(void);

#endif