#ifndef __MPU6050_H
#define __MPU6050_H

#ifdef __cplusplus
extern "C" {
#endif

#include "I2C.h"

typedef struct MPU6050 {
  I2C_Device *i2c;
} MPU6050;

MPU6050 MPU6050_Init(I2C_Device *i2c);

int MPU6050_Setup(MPU6050 *self);

void MPU6050_Read_All(MPU6050 *self, int16_t *accel, int16_t *gyro);

#ifdef __cplusplus
}
#endif

#endif /* __MPU6050_H */
