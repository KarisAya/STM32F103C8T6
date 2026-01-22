#ifndef __MPU6050_H
#define __MPU6050_H

#include <stdint.h>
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
  /// 配置时钟源 取值: 0b000, 0b001, 0b010, 0b011, 0b100, 0b101, 0b110, 0b111
  /**
   * @brief 配置时钟源
   *
   * @note 0 内部 8MHz 振荡器
   * @note 1 PLL 配合 X 轴陀螺仪参考
   * @note 2 PLL 配合 Y 轴陀螺仪参考
   * @note 3 PLL 配合 Z 轴陀螺仪参考
   * @note 4 PLL 配合外部 32.768KHz 晶振
   * @note 5 PLL 配合外部 19.2MHz 晶振
   * @note 7 PLL 停止时钟
   */
  uint8_t CLOCK;
  uint8_t LP_CYCLE;
  uint8_t LP_WAKE_CTRL
} MPU6050_Gonfig;

typedef struct MPU6050_Status {
  double Accel_X;
  double Accel_Y;
  double Accel_Z;
  double Gyro_X;
  double Gyro_Y;
  double Gyro_Z;
  double Temperature;
} MPU6050_Status;

typedef struct MPU6050 {
  I2C_Device *i2c;
  double Accel_LSB;
  double Gyro_LSB;
  void (*Power)(struct MPU6050 *self, uint8_t state);
  void (*Setup)(struct MPU6050 *self, MPU6050_Gonfig config);
  MPU6050_Status (*GetStatus)(struct MPU6050 *self);
} MPU6050;

MPU6050 MPU6050_Init(I2C_Device *i2c, GPIO_PinState AD0);

#ifdef __cplusplus
}
#endif

#endif /* __MPU6050_H */
