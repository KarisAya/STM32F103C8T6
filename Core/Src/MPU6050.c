#include "MPU6050.h"

MPU6050 MPU6050_Rest(MPU6050 *self) {
  uint8_t data;
  self->i2c->Read(self->i2c, data);

  // 1. 先读出当前寄存器的值，防止误改其他位（如时钟源选择）
  HAL_I2C_Mem_Read(hi2c, MPU6050_ADDR, MPU6050_PWR_MGMT_1, 1, &data, 1, 100);

  // 2. 将第 6 位置 1 (0x40 = 0100 0000)
  data |= 0x40;

  // 3. 写回寄存器
  HAL_I2C_Mem_Write(hi2c, MPU6050_ADDR, MPU6050_PWR_MGMT_1, 1, &data, 1, 100);
}

MPU6050 MPU6050_Init(I2C_Device *i2c) {
  i2c->address = 0x68;
  struct MPU6050 device = {
      .i2c = i2c,
  };
  return device;
}