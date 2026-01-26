#include "MPU6500.h"

static inline void MPU6500_SampleInterval(MPU6500 *self, uint8_t interval) {
  uint8_t mem = 0x19;
  self->i2c->MemWrite(self->i2c, &mem, 1, &interval, 1);
}

static inline void MPU6500_AccelRangeConfig(MPU6500 *self, uint8_t range) {
  uint8_t mem = 0x1C, data;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  range = range & 0b00000011;
  self->Accel_LSB = (double)(16384 >> range);
  data = (data & 0b11100111) | (range << 3);
  self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
}

static inline void MPU6500_AccelDLPFConfig(MPU6500 *self, uint8_t dlpf) {
  uint8_t mem = 0x1D, data;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  data = (data & 0b11111000) | (dlpf & 0b00000111);
  self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
}

static inline void MPU6500_AccelFastModeConfig(MPU6500 *self, uint8_t mode) {
  uint8_t mem = 0x1D, data;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  data = (data & 0b11110111) | ((mode & 0b00000001) << 3);
  self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
}

static inline void MPU6500_GyroRangeConfig(MPU6500 *self, uint8_t range) {
  uint8_t mem = 0x1B, data;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  range = range & 0b00000011;
  self->Gyro_LSB = (double)(131.0 / (1 << range));
  data = (data & 0b11100111) | (range << 3);
  self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
}

static inline void MPU6500_GyroDLPFConfig(MPU6500 *self, uint8_t dlpf) {
  uint8_t mem = 0x1A, data;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  data = (data & 0b11111000) | (dlpf & 0b00000111);
  self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
}

static inline void MPU6500_GyroFastModeConfig(MPU6500 *self, uint8_t mode) {
  uint8_t mem = 0x1B, data;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  data = (data & 0b11111100) | (mode & 0b00000011);
  self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
}

/// state 1 启用 0 休眠
void MPU6500_Power(MPU6500 *self, uint8_t state) {
  uint8_t mem = 0x6B, data;
  self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
  state = (!state) << 6;
  data = (data & 0b10111111) | state;
  self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
}

void MPU6500_Reset(MPU6500 *self) {
  uint8_t mem = 0x6B, pwm1 = 0b10000000;
  self->i2c->MemWrite(self->i2c, &mem, 1, &pwm1, 1);
  HAL_Delay(100);
}

void MPU6500_Setup(MPU6500 *self, MPU6500_Gonfig config) {
  MPU6500_Reset(self);
  {  // 检测 ID
    uint8_t mem = 0x75, data;
    self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
    ASSERT(data == 0x70);
  }
  {  // 唤醒
    uint8_t mem, data;
    mem = 0x6B;
    self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
    data = data & 0b10111111;
    self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
  }
  MPU6500_AccelRangeConfig(self, config.AccelRange);
  MPU6500_GyroRangeConfig(self, config.GyroRange);
  if (config.LP_CYCLE) {
    uint8_t mem, data;
    mem = 0x1E, data = config.LP_ACCEL_ODR & 0b00001111;
    self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
    mem = 0x6C, data = 0b00000111;
    self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
    mem = 0x6B;
    self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
    data = data | 0b00101000;
    self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
  } else {
    uint8_t mem = 0x6B, data;
    self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
    if (config.CLOCK) data = (data & 0b11111000) | (config.CLOCK & 0b00000111);
    self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
    MPU6500_AccelDLPFConfig(self, config.AccelDLPF);
    MPU6500_AccelFastModeConfig(self, config.AccelFastMode);
    MPU6500_GyroDLPFConfig(self, config.GyroDLPF);
    MPU6500_GyroFastModeConfig(self, config.GyroFastMode);
    if (config.SampleInterval) MPU6500_SampleInterval(self, config.SampleInterval);
  }
}
static inline int16_t combine_bytes(uint8_t h, uint8_t l) {
  return (((int16_t)h) << 8 | l);
}

MPU6500_Status MPU6500_GetStatus(MPU6500 *self) {
  uint8_t mem = 0x3B, data[14];
  self->i2c->MemRead(self->i2c, &mem, 1, data, 14);
  return (MPU6500_Status){
      .Accel_X = (double)combine_bytes(data[0], data[1]) / self->Accel_LSB,
      .Accel_Y = (double)combine_bytes(data[2], data[3]) / self->Accel_LSB,
      .Accel_Z = (double)combine_bytes(data[4], data[5]) / self->Accel_LSB,
      .Gyro_X = (double)combine_bytes(data[8], data[9]) / self->Gyro_LSB,
      .Gyro_Y = (double)combine_bytes(data[10], data[11]) / self->Gyro_LSB,
      .Gyro_Z = (double)combine_bytes(data[12], data[13]) / self->Gyro_LSB,
      .Temperature = (double)combine_bytes(data[6], data[7]) / 333.87 + 21.0,
  };
}

MPU6500 MPU6500_Init(I2C_Device *i2c, GPIO_PinState AD0) {
  i2c->address = (0x68 + (AD0 == GPIO_PIN_SET)) << 1;
  return (MPU6500){
      .i2c = i2c,
      .Reset = MPU6500_Reset,
      .Power = MPU6500_Power,
      .Setup = MPU6500_Setup,
      .GetStatus = MPU6500_GetStatus,
  };
}
