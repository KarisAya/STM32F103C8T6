#include "MPU6050.h"

#include <stdint.h>

#include "main.h"

#define WHO_AM_I_REG 0x75
#define PWR_MGMT_1 0x6B
#define SMPLRT_DIV 0x19
#define ACCEL_CONFIG 0x1C
#define GYRO_CONFIG 0x1B
#define ACCEL_XOUT_H 0x3B
#define GYRO_XOUT_H 0x43
#define TEMP_OUT_H 0x41

int MPU6050_Setup(MPU6050 *self) {
  uint8_t mem, data;
  // 1. 检查 WHO_AM_I 寄存器
  mem = 0x75;  // WHO_AM_I
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  if (data != 0x68) return data;
  // 2. 唤醒传感器 (电源管理寄存器写 0)
  mem = 0x6B, data = 0x00;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  // 3. 设置采样率分频 = 7 (1kHz / (1+7) = 125Hz)
  mem = 0x19, data = 0x07;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  // 4. 加速度计配置 (+/- 2g)
  mem = 0x1C, data = 0x00;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  // 5. 陀螺仪配置 (+/- 250 deg/s)
  mem = 0x1B, data = 0x00;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  return 0;
}

void MPU6050_Read_All(MPU6050 *self, int16_t *accel, int16_t *gyro) {
  uint8_t mem, data[14];
  // 从 ACCEL_XOUT_H 开始连续读取 14 个字节 (6个加速度, 2个温度, 6个陀螺仪)
  mem = 0x3B;
  self->i2c->MemRead(self->i2c, &mem, 1, data, 14);
  // 拼接加速度数据
  accel[0] = (int16_t)(data[0] << 8 | data[1]);
  accel[1] = (int16_t)(data[2] << 8 | data[3]);
  accel[2] = (int16_t)(data[4] << 8 | data[5]);
  // 拼接陀螺仪数据
  gyro[0] = (int16_t)(data[8] << 8 | data[9]);
  gyro[1] = (int16_t)(data[10] << 8 | data[11]);
  gyro[2] = (int16_t)(data[12] << 8 | data[13]);
}

MPU6050 MPU6050_Init(I2C_Device *i2c) {
  i2c->address = 0xD0;
  struct MPU6050 device = {
      .i2c = i2c,
  };
  return device;
}