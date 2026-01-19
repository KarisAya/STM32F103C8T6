#include "MPU6050.h"

void MPU6050_AddressUpdate(MPU6050 *self) {
  self->Address = 0x68 + self->AD0_Port == NULL ? 0x00 : !!HAL_GPIO_ReadPin(self->AD0_Port, self->AD0_Pin);
}

MPU6050 MPU6050_Init(I2C_Device *i2c) {
  struct MPU6050 device = {
      .i2c = i2c,
      .AD0_Port = NULL,
      .AD0_Pin = 0,
      .Address = 0x68,
      .AddressUpdate = MPU6050_AddressUpdate,
  };
  return device;
}