#include "MPU6500.h"

#include <math.h>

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

void MPU6500_Setup(MPU6500 *self, MPU6500_Config config) {
  MPU6500_Reset(self);
  {  // 检测 ID
    uint8_t mem = 0x75, data;
    self->i2c->MemRead(self->i2c, &mem, 1, &data, 1);
    ASSERT(data == 0x70);
  }
  // 唤醒
  uint8_t PWR_MGMT_1_ADDR = 0x6B, PWR_MGMT_1;
  self->i2c->MemRead(self->i2c, &PWR_MGMT_1_ADDR, 1, &PWR_MGMT_1, 1);
  PWR_MGMT_1 = PWR_MGMT_1 & 0b10111111;
  self->i2c->MemWrite(self->i2c, &PWR_MGMT_1_ADDR, 1, &PWR_MGMT_1, 1);
  // 配置量程
  MPU6500_AccelRangeConfig(self, config.AccelRange);
  MPU6500_GyroRangeConfig(self, config.GyroRange);
  if (config.LP_CYCLE) {
    uint8_t mem, data;
    mem = 0x1E, data = config.LP_ACCEL_ODR & 0b00001111;  // 配置低功耗采样频率
    self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
    mem = 0x6C, data = 0b00000111;  // 关闭三轴陀螺仪
    self->i2c->MemWrite(self->i2c, &mem, 1, &data, 1);
    PWR_MGMT_1 = PWR_MGMT_1 | 0b00101000;  // 启用低功耗模式
    self->i2c->MemWrite(self->i2c, &PWR_MGMT_1_ADDR, 1, &PWR_MGMT_1, 1);
  } else {
    if (config.CLOCK) PWR_MGMT_1 = (PWR_MGMT_1 & 0b11111000) | (config.CLOCK & 0b00000111);
    self->i2c->MemWrite(self->i2c, &PWR_MGMT_1_ADDR, 1, &PWR_MGMT_1, 1);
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

#define PI 3.14159265358979323846f
void MPU6500_CalibrateAHRS(MPU6500 *self, uint16_t samples) {
  double sum_gx = 0, sum_gy = 0, sum_gz = 0;
  double sum_ax = 0, sum_ay = 0, sum_az = 0;
  double sum_temp = 0;
  uint8_t data[14];
  uint8_t mem = 0x3B;
  HAL_Delay(100);
  for (uint16_t i = 0; i < samples; i++) {
    self->i2c->MemRead(self->i2c, &mem, 1, data, 14);
    sum_ax += (double)combine_bytes(data[0], data[1]);
    sum_ay += (double)combine_bytes(data[2], data[3]);
    sum_az += (double)combine_bytes(data[4], data[5]);
    sum_temp += (double)combine_bytes(data[6], data[7]);
    sum_gx += (double)combine_bytes(data[8], data[9]);
    sum_gy += (double)combine_bytes(data[10], data[11]);
    sum_gz += (double)combine_bytes(data[12], data[13]);
    HAL_Delay(2);
  }
  // 计算加速度计平均零偏
  self->vAHRS.AccelBias_X = sum_ax / samples;
  self->vAHRS.AccelBias_Y = sum_ay / samples;
  self->vAHRS.AccelBias_Z = sum_az / samples - self->Accel_LSB;
  // 计算陀螺仪平均零偏
  self->vAHRS.GyroBias_X = sum_gx / samples;
  self->vAHRS.GyroBias_Y = sum_gy / samples;
  self->vAHRS.GyroBias_Z = sum_gz / samples;

  self->vAHRS.GyroUnit = PI / (self->Gyro_LSB * 180.0);
  self->vAHRS.TEMP_REF = sum_temp / samples;
}

void MPU6500_UpdateAHRS(MPU6500 *self, double dt) {
#define Kp 2.0f    // 比例增益（决定加速度计修正速度）
#define Ki 0.005f  // 积分增益

#define GYRO_X_TEMP_K 0.00f  // X轴陀螺仪斜率，需要测试获得
#define GYRO_Y_TEMP_K 0.00f  // Y轴陀螺仪斜率，需要测试获得
#define GYRO_Z_TEMP_K 0.00f  // Z轴陀螺仪斜率，需要测试获得

  if (dt > 2.0) {
    self->vAHRS.w = 1.0;
    self->vAHRS.x = 0.0;
    self->vAHRS.y = 0.0;
    self->vAHRS.z = 0.0;
    self->vAHRS.integralFBx = 0.0;
    self->vAHRS.integralFBy = 0.0;
    self->vAHRS.integralFBz = 0.0;
    return;
  }

  uint8_t mem = 0x3B, data[14];
  self->i2c->MemRead(self->i2c, &mem, 1, data, 14);
  double w = self->vAHRS.w, x = self->vAHRS.x, y = self->vAHRS.y, z = self->vAHRS.z;
  // 1. 加速度计数据归一化
  double ax = (double)combine_bytes(data[0], data[1]) - self->vAHRS.AccelBias_X;
  double ay = (double)combine_bytes(data[2], data[3]) - self->vAHRS.AccelBias_Y;
  double az = (double)combine_bytes(data[4], data[5]) - self->vAHRS.AccelBias_Z;
  double norm = sqrt(ax * ax + ay * ay + az * az);
  if (norm < 0.0001f) return;
  ax /= norm;
  ay /= norm;
  az /= norm;
  // 2. 提取重力分量在机体坐标系下的投影
  double vx = 2 * (x * z - w * y);
  double vy = 2 * (w * x + y * z);
  double vz = w * w - x * x - y * y + z * z;
  // 3. 误差计算（叉乘）
  double ex = (ay * vz - az * vy);
  double ey = (az * vx - ax * vz);
  double ez = (ax * vy - ay * vx);
  // 4. 误差积分
  self->vAHRS.integralFBx += ex * Ki * dt;
  self->vAHRS.integralFBy += ey * Ki * dt;
  self->vAHRS.integralFBz += ez * Ki * dt;
  // 5. 使用反馈修正角速度
  double dT = ((double)combine_bytes(data[6], data[7]) - self->vAHRS.TEMP_REF) / 333.87 + 21.0;
  double gx = (double)combine_bytes(data[8], data[9]) - GYRO_X_TEMP_K * dT - self->vAHRS.GyroBias_X;
  double gy = (double)combine_bytes(data[10], data[11]) - GYRO_Y_TEMP_K * dT - self->vAHRS.GyroBias_Y;
  double gz = (double)combine_bytes(data[12], data[13]) - GYRO_Z_TEMP_K * dT - self->vAHRS.GyroBias_Z;
  gx = gx * self->vAHRS.GyroUnit + Kp * ex + self->vAHRS.integralFBx;
  gy = gy * self->vAHRS.GyroUnit + Kp * ey + self->vAHRS.integralFBy;
  gz = gz * self->vAHRS.GyroUnit + Kp * ez + self->vAHRS.integralFBz;
  // 6. 一阶龙格库塔法更新四元数
  double _w = w, _x = x, _y = y, _z = z;
  w += (-_x * gx - _y * gy - _z * gz) * (0.5 * dt);
  x += (_w * gx + _y * gz - _z * gy) * (0.5 * dt);
  y += (_w * gy - _x * gz + _z * gx) * (0.5 * dt);
  z += (_w * gz + _x * gy - _y * gx) * (0.5 * dt);
  // 7. 四元数归一化
  norm = sqrt(w * w + x * x + y * y + z * z);
  self->vAHRS.w = w / norm;
  self->vAHRS.x = x / norm;
  self->vAHRS.y = y / norm;
  self->vAHRS.z = z / norm;
}

EulerAngles MPU6500_EulerAngles(MPU6500 *self) {
  EulerAngles angles;
  double w = self->vAHRS.w;
  double x = self->vAHRS.x;
  double y = self->vAHRS.y;
  double z = self->vAHRS.z;
  // 1. Roll (x-axis rotation)
  double sinr_cosp = 2 * (w * x + y * z);
  double cosr_cosp = 1 - 2 * (x * x + y * y);
  angles.roll = atan2(sinr_cosp, cosr_cosp);
  // 2. Pitch (y-axis rotation)
  double sinp = 2 * (w * y - z * x);
  if (fabs(sinp) >= 1)
    angles.pitch = copysign(M_PI / 2, sinp);  // 使用 90 度，保持符号
  else
    angles.pitch = asin(sinp);
  // 3. Yaw (z-axis rotation)
  double siny_cosp = 2 * (w * z + x * y);
  double cosy_cosp = 1 - 2 * (y * y + z * z);
  angles.yaw = atan2(siny_cosp, cosy_cosp);
  // 转换为角度制 (Degree)
  angles.roll *= 180.0f / PI;
  angles.pitch *= 180.0f / PI;
  angles.yaw *= 180.0f / PI;
  return angles;
}
// 初始化 DWT
void DWT_Init(void) {
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}
MPU6500 MPU6500_Init(I2C_Device *i2c, GPIO_PinState AD0) {
  i2c->address = (0x68 + (AD0 == GPIO_PIN_SET)) << 1;
  return (MPU6500){
      .i2c = i2c,
      .Reset = MPU6500_Reset,
      .Power = MPU6500_Power,
      .Setup = MPU6500_Setup,
      .GetStatus = MPU6500_GetStatus,
      .CalibrateAHRS = MPU6500_CalibrateAHRS,
      .UpdateAHRS = MPU6500_UpdateAHRS,
      .EulerAngles = MPU6500_EulerAngles,
      .vAHRS = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
  };
}
