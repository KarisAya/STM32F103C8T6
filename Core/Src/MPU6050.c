#include "MPU6050.h"

#define ACCEL_XOUT_H 0x3B
#define GYRO_XOUT_H 0x43
#define TEMP_OUT_H 0x41
static inline void MPU6050_DLPFConfig(MPU6050 *self, uint8_t dlpf) {
  uint8_t mem = 0x1A, data;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  data = (data & 0b11111000) | (dlpf & 0b00000111);
  self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
}
static inline void MPU6050_SampleInterval(MPU6050 *self, uint8_t interval) {
  uint8_t mem = 0x19;
  self->i2c->MemWrite(self->i2c, &mem, 1, &interval, 1);
}

static inline void MPU6050_AccelConfig(MPU6050 *self, uint8_t config) {
  uint8_t mem = 0x1C;
  config = config & 0b00011000;
  self->Accel_LSB = (double)(16384 >> config);
  self->i2c->MemWrite(self->i2c, &mem, 1, &config, 1);
}
static inline void MPU6050_GyroConfig(MPU6050 *self, uint8_t config) {
  uint8_t mem = 0x1B;
  config = config & 0b00011000;
  self->Gyro_LSB = (double)(262.0 / (2 >> config));
  self->i2c->MemWrite(self->i2c, &mem, 1, &config, 1);
}
void MPU6050_Power(MPU6050 *self, uint8_t state) {
  uint8_t mem = 0x6B, data;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  state = (!!state) << 6;
  data = (data | 0b10111111) & state;
  self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
}
void MPU6050_Setup(MPU6050 *self, MPU6050_Gonfig config) {
  {
    uint8_t mem = 0x75, data;
    self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
    // ASSERT(data == 0x68);  // 兼容 MPU6500 或其他一些兼容芯片这里不进行严格检测
    ASSERT(!(data == 0xFF || data == 0x00));
  }
  if (config.DLPF) MPU6050_DLPFConfig(self, config.DLPF);
  if (config.SampleInterval) MPU6050_SampleInterval(self, config.SampleInterval);
  if (config.Accel) MPU6050_AccelConfig(self, config.Accel);
  if (config.Gyro) MPU6050_GyroConfig(self, config.Gyro);
}
static inline int16_t combine_bytes(uint8_t h, uint8_t l) {
  return (((int16_t)h) << 8 | l);
}
MPU6050_Status MPU6050_GetStatus(MPU6050 *self) {
  uint8_t mem = 0x3B, data[14];
  self->i2c->MemRead(self->i2c, &mem, 1, data, 14);
  MPU6050_Status status = {
      .Accel_X = (double)combine_bytes(data[0], data[1]) / self->Accel_LSB,
      .Accel_Y = (double)combine_bytes(data[2], data[3]) / self->Accel_LSB,
      .Accel_Z = (double)combine_bytes(data[4], data[5]) / self->Accel_LSB,
      .Gyro_X = (double)combine_bytes(data[8], data[9]) / self->Gyro_LSB,
      .Gyro_Y = (double)combine_bytes(data[10], data[11]) / self->Gyro_LSB,
      .Gyro_Z = (double)combine_bytes(data[12], data[13]) / self->Gyro_LSB,
  };
  return status;
}

MPU6050 MPU6050_Init(I2C_Device *i2c, GPIO_PinState AD0) {
  i2c->address = 0xD0 + (AD0 == GPIO_PIN_SET);
  struct MPU6050 device = {
      .i2c = i2c,
      .Power = MPU6050_Power,
      .Setup = MPU6050_Setup,
      .GetStatus = MPU6050_GetStatus,
  };
  return device;
}
