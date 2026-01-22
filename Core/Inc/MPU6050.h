#ifndef __MPU6050_H
#define __MPU6050_H

#ifdef __cplusplus
extern "C" {
#endif

#include "I2C.h"

typedef struct MPU6050_Gonfig {
  /// 配置低通滤波器 取值: 0b001, 0b011, 0b111
  uint8_t DLPF;
  /// 配置采样率周期 取值: 0 ~ 255：interval + 1
  uint8_t SampleInterval;
  /// 配置加速度计量程 取值: 0 ~ 3: +/-2^(config + 1)g
  uint8_t Accel;
  /// 配置陀螺仪计量程 取值: 0 ~ 3: +/-250*(config + 1) deg/s
  uint8_t Gyro;
} MPU6050_Gonfig;

typedef struct MPU6050 {
  I2C_Device *i2c;
  void (*Setup)(struct MPU6050 *self, MPU6050_Gonfig config);
  void (*Power)(struct MPU6050 *self, uint8_t state);
} MPU6050;

MPU6050 MPU6050_Init(I2C_Device *i2c, GPIO_PinState AD0);

#ifdef __cplusplus
}
#endif

#endif /* __MPU6050_H */
