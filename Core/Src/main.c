#include "main.h"

#include "I2C.h"
#include "MPU6500.h"
#include "SSD1306.h"

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_PULLDOWN);
}
int main(void) {
  MyInit();
  MX_GPIO_Init();
  // I2C_Device device;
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
  I2C_Software_Handle i2c_handle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
      .timeout = 400,
  };
  I2C_Software_Handle_Setup(&i2c_handle);
  /*配置 I2C*/
  I2C_Device SSD1306_i2c = I2C_Software_Init(&i2c_handle);
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  logger.FullScreen(&logger);
  logger.Clear(&logger);
  /*创建logger显示实例*/
  I2C_Device MPU6500_i2c = I2C_Software_Init(&i2c_handle);
  MPU6500 imu = MPU6500_Init(&MPU6500_i2c, GPIO_PIN_RESET);
  {
    MPU6500_Gonfig config = {
        .AccelRange = 0x00,
        .AccelDLPF = 0x03,
        .AccelFastMode = 0x00,
        .GyroRange = 0x00,
        .GyroDLPF = 0x03,
        .GyroFastMode = 0x00,
        .SampleInterval = 0,
        .CLOCK = 0,
        .LP_CYCLE = 1,
        .LP_ACCEL_ODR = 0x02,
    };
    imu.Setup(&imu, config);
  }
  /*创建姿态传感器实例*/
  for (int i = 0; 1; ++i) {
    MPU6500_Status status = imu.GetStatus(&imu);
    logger.Line = 0;
    logger.Column = 0;
    logger.PrintFormat(&logger, "AX:%f\t", status.Accel_X);
    logger.Line = 1;
    logger.Column = 0;
    logger.PrintFormat(&logger, "AY:%f\t", status.Accel_Y);
    logger.Line = 2;
    logger.Column = 0;
    logger.PrintFormat(&logger, "AZ:%f\t", status.Accel_Z);
    logger.Line = 3;
    logger.Column = 0;
    logger.PrintFormat(&logger, "T:%f\t", status.Temperature);
  }
}
