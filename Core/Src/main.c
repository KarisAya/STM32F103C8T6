#include "main.h"

#include "I2C.h"
// 临时
#include "MPU6050.h"
#include "logger.h"
#include "stm32f1xx_hal_gpio.h"

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_PULLDOWN);
}
int main(void) {
  MyInit();
  MX_GPIO_Init();
  I2C_Device device;
  // I2C_HandleTypeDef hi2c = I2C_HANDLE_SETUP(2);
  // I2C_Hardware_Handle handle = {
  //     .hi2c = &hi2c,
  //     .SCL_Port = GPIOB,
  //     .SCL_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6,
  //     .SDA_Port = GPIOB,
  //     .SDA_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7,
  //     .timeout = 400,
  // };
  // device = I2C_Hardware_Init(&handle);
  // ASSERT(HAL_I2C_Init(&hi2c) == HAL_OK);

  __HAL_RCC_GPIOB_CLK_ENABLE();
  I2C_Software_Handle softhandle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
      .timeout = 400,
  };
  I2C_Software_Handle_Setup(&softhandle);
  device = I2C_Software_Init(&softhandle);
  logger = SSD1306_Init(&device);
  logger.FullScreen(&logger);
  logger.Clear(&logger);
  I2C_Device device_MPU6050 = I2C_Software_Init(&softhandle);
  MPU6050 mpu6050 = MPU6050_Init(&device_MPU6050, GPIO_PIN_RESET);
  logger.Line = 0;
  logger.Column = 0;
  logger.PrintFormat(&logger, "CODE %X\t", MPU6050_Setup(&mpu6050));
  HAL_Delay(200);
  int16_t Accel[3], Gyro[3];
  for (int i = 0; 1; ++i) {
    MPU6050_Read_All(&mpu6050, Accel, Gyro);
    logger.Line = 0;
    logger.Column = 0;
    double Accel_X = Accel[0] / 16384.0 * 9.80665;
    logger.PrintFormat(&logger, "AX:%f\t", Accel_X);
    logger.Line = 1;
    logger.Column = 0;
    double Accel_Y = Accel[1] / 16384.0 * 9.80665;
    logger.PrintFormat(&logger, "AY:%f\t", Accel_Y);
    logger.Line = 2;
    logger.Column = 0;
    double Accel_Z = Accel[2] / 16384.0 * 9.80665;
    logger.PrintFormat(&logger, "AZ:%f\t", Accel_Z);
  }
}
