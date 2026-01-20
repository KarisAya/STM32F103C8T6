#include "MPU6050.h"

#include <stdint.h>

#define WHO_AM_I_REG 0x75
#define PWR_MGMT_1 0x6B
#define SMPLRT_DIV 0x19
#define ACCEL_CONFIG 0x1C
#define GYRO_CONFIG 0x1B
#define ACCEL_XOUT_H 0x3B
#define GYRO_XOUT_H 0x43
#define TEMP_OUT_H 0x41

// 临时
#include "logger.h"

void MPU6050_Setup(MPU6050 *self) {
  uint8_t check, addr;
  uint8_t data[2];
  addr = 0x75;
  self->i2c->MemRead(self->i2c, &addr, 1, &check, 1);
  if (check != 0x68) {
    logger.PrintFormat(&logger, "MPU6050: WHO_AM_I");
    return;
  }
  addr = 0x6B, data = 0x00;
  data[0] = 0x6B;

  self->i2c->Write(self->i2c, &data, 1);
  HAL_I2C_Mem_Write(hi2c, MPU6050_ADDR, PWR_MGMT_1, 1, &data, 1, 100);

  // 3. 设置采样率 (SMPLRT_DIV 写 0x07 -> 1kHz)
  data = 0x07;
  HAL_I2C_Mem_Write(hi2c, MPU6050_ADDR, SMPLRT_DIV, 1, &data, 1, 100);

  // 4. 配置加速度计量程 (+/- 2g)
  data = 0x00;
  HAL_I2C_Mem_Write(hi2c, MPU6050_ADDR, ACCEL_CONFIG, 1, &data, 1, 100);

  // 5. 配置陀螺仪量程 (+/- 250 deg/s)
  data = 0x00;
  HAL_I2C_Mem_Write(hi2c, MPU6050_ADDR, GYRO_CONFIG, 1, &data, 1, 100);
}

MPU6050 MPU6050_Init(I2C_Device *i2c) {
  i2c->address = 0xD0;
  struct MPU6050 device = {
      .i2c = i2c,
  };
  return device;
}