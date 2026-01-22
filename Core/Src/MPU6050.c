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
  config = config & 0b00000011;
  self->i2c->MemWrite(self->i2c, &mem, 1, &config, 1);
}
static inline void MPU6050_GyroConfig(MPU6050 *self, uint8_t config) {
  uint8_t mem = 0x1B;
  config = config & 0b00000011;
  self->i2c->MemWrite(self->i2c, &mem, 1, &config, 1);
}
void MPU6050_Power(MPU6050 *self, uint8_t state) {
  uint8_t mem = 0x6B;
  state = !!state;
  self->i2c->MemWrite(self->i2c, &mem, 1, &state, 1);
}
void MPU6050_Setup(MPU6050 *self, MPU6050_Gonfig config) {
  {
    uint8_t mem = 0x75, data;
    self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
    // ASSERT(data == 0x68);  // 兼容 MPU6500 或其他一些兼容芯片这里不进行严格检测
    ASSERT(!(data == 0xFF || data == 0x00));
  }
  MPU6050_Power(self, 0x00);
  if (config.DLPF) MPU6050_DLPFConfig(self, config.DLPF);
  if (config.SampleInterval) MPU6050_SampleInterval(self, config.SampleInterval);
  if (config.Accel) MPU6050_AccelConfig(self, config.Accel);
  if (config.Gyro) MPU6050_GyroConfig(self, config.Gyro);
}
static inline int16_t combine_bytes(uint8_t h, uint8_t l) {
  return (((int16_t)h) << 8 | l);
}

MPU6050 MPU6050_Init(I2C_Device *i2c, GPIO_PinState AD0) {
  i2c->address = 0xD0 + (AD0 == GPIO_PIN_SET);
  struct MPU6050 device = {
      .i2c = i2c,
      .Setup = MPU6050_Setup,
      .Power = MPU6050_Power,
  };
  return device;
}

void MPU6050_Read_All(MPU6050 *self, int16_t *accel, int16_t *gyro) {
  uint8_t mem, data[14];
  // 从 ACCEL_XOUT_H 开始连续读取 14 个字节 (6个加速度, 2个温度, 6个陀螺仪)
  mem = 0x3B;
  self->i2c->MemRead(self->i2c, &mem, 1, data, 14);
  // 拼接加速度数据
  accel[0] = (int16_t)(((int16_t)data[0]) << 8 | data[1]);
  accel[1] = (int16_t)(((int16_t)data[2]) << 8 | data[3]);
  accel[2] = (int16_t)(((int16_t)data[4]) << 8 | data[5]);
  // 拼接陀螺仪数据
  gyro[0] = (int16_t)(data[8] << 8 | data[9]);
  gyro[1] = (int16_t)(data[10] << 8 | data[11]);
  gyro[2] = (int16_t)(data[12] << 8 | data[13]);
}
