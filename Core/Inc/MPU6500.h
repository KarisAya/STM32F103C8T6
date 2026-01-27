#ifndef __MPU6500_H
#define __MPU6500_H

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#include "I2C.h"

typedef struct MPU6500_Gonfig {
  /**
   * @brief 配置加速度计低通滤波器
   *
   * @note 0/1 218.1Hz	1.88ms	1kHz
   * @note 2 99.0Hz 2.88ms 1kHz
   * @note 3 44.8Hz 4.88ms 1kHz
   * @note 4 21.2Hz 8.88ms 1kHz
   * @note 5 10.2Hz 16.83ms 1kHz
   * @note 6 5.05Hz 32.48ms 1kHz
   * @note 7 420Hz 1.94ms 1kHz
   */
  uint8_t AccelDLPF;
  /// 配置加速度计量程 取值: 0 ~ 3: +/-2^(config + 1)g
  uint8_t AccelRange;
  /**
   * @brief 配置加速度计快速模式
   *
   * @note 0b00 1kHz DLPF
   * @note 0b01 4kHz 1130Hz 0.75 ms
   */
  uint8_t AccelFastMode;
  /**
   * @brief 配置陀螺仪低通滤波器
   *
   * @note 0 250Hz 0.97ms 8kHz
   * @note 1 184Hz 2.9ms 1kHz
   * @note 2 92Hz 3.9ms 1kHz
   * @note 3 41Hz 5.9ms 1kHz
   * @note 4 20Hz 9.9ms 1kHz
   * @note 5 10Hz 17.85ms 1kHz
   * @note 6 5Hz 33.48ms 1kHz
   * @note 7 3600Hz 0.17ms 8kHz
   */
  uint8_t GyroDLPF;
  /// 配置陀螺仪计量程 取值: 0 ~ 3: +/-250*(config + 1) deg/s
  uint8_t GyroRange;
  /**
   * @brief 配置陀螺仪快速模式
   *
   * @note 0b00 1kHz DLPF
   * @note 0b01 32kHz 8800Hz 0.064ms
   * @note 0b10 32kHz 3600Hz 0.11ms
   * @note 0b11 8kHz 1200Hz 0.33ms
   */
  uint8_t GyroFastMode;
  /// 配置采样率周期 取值: 0 ~ 255：interval + 1
  uint8_t SampleInterval;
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
  /// 配置低功耗模式 取值:1 开启低功耗模式 0 关闭低功耗模式
  uint8_t LP_CYCLE;
  /**
   * @brief 配置低功耗模式采样频率
   *
   * @note 当 LP_CYCLE = 1 时生效
   * @note 0 0.24 Hz
   * @note 1 0.49 Hz
   * @note 2 0.98 Hz
   * @note 3 1.95 Hz
   * @note 4 3.91 Hz
   * @note 5 7.81 Hz
   * @note 6 15.63 Hz
   * @note 7 31.25 Hz
   * @note 8 62.50 Hz
   * @note 9 125 Hz
   * @note 10 250 Hz
   * @note 11 500 Hz
   */
  uint8_t LP_ACCEL_ODR;
} MPU6500_Config;

typedef struct MPU6500_Status {
  double Accel_X, Accel_Y, Accel_Z;
  double Gyro_X, Gyro_Y, Gyro_Z;
  double Temperature;
} MPU6500_Status;

typedef struct {
  double w, x, y, z;                             // 四元数分量
  double integralFBx, integralFBy, integralFBz;  // 积分反馈误差
  double AccelBias_X, AccelBias_Y, AccelBias_Z;
  double GyroBias_X, GyroBias_Y, GyroBias_Z;
  double GyroUnit;
  double TEMP_REF;
} MPU6500_AHRS;

typedef struct {
  double roll;   // 横滚角 (X轴)
  double pitch;  // 俯仰角 (Y轴)
  double yaw;    // 偏航角 (Z轴)
} EulerAngles;

typedef struct MPU6500 {
  I2C_Device *i2c;
  double Accel_LSB;
  double Gyro_LSB;
  void (*Reset)(struct MPU6500 *self);
  /// state 1 启用 0 休眠
  void (*Power)(struct MPU6500 *self, uint8_t state);
  void (*Setup)(struct MPU6500 *self, MPU6500_Config config);
  MPU6500_Status (*GetStatus)(struct MPU6500 *self);
  void (*CalibrateAHRS)(struct MPU6500 *self, uint16_t samples);
  void (*UpdateAHRS)(struct MPU6500 *self, double dt);
  EulerAngles (*EulerAngles)(struct MPU6500 *self);
  MPU6500_AHRS vAHRS;
} MPU6500;

MPU6500 MPU6500_Init(I2C_Device *i2c, GPIO_PinState AD0);

#ifdef __cplusplus
}
#endif

#endif /* __MPU6500_H */
