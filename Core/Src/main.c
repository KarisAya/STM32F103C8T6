#include "main.h"

#include "I2C.h"
#include "MPU6500.h"
#include "SSD1306.h"

#define HARDWARE_I2C
static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_PULLDOWN);
}

int main(void) {
  MyInit();
  MX_GPIO_Init();
#ifdef HARDWARE_I2C
  I2C_HandleTypeDef hi2c = I2C_HANDLE_SETUP(2);
  I2C_Hardware_Handle i2c_handle = {
      .hi2c = &hi2c,
      .SCL_Port = GPIOB,
      .SCL_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6,
      .SDA_Port = GPIOB,
      .SDA_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7,
      .timeout = 400,
  };
  I2C_Hardware_Handle_Setup(&i2c_handle);
  ASSERT(HAL_I2C_Init(&hi2c) == HAL_OK);
  I2C_Device SSD1306_i2c = I2C_Hardware_Init(&i2c_handle);
  I2C_Device MPU6500_i2c = I2C_Hardware_Init(&i2c_handle);
#else
  __HAL_RCC_GPIOB_CLK_ENABLE();
  I2C_Software_Handle i2c_handle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
      .timeout = 400,
  };
  I2C_Software_Handle_Setup(&i2c_handle);
  HAL_Delay(100);
  /*配置 I2C*/
  I2C_Device SSD1306_i2c = I2C_Software_Init(&i2c_handle);
  I2C_Device MPU6500_i2c = I2C_Software_Init(&i2c_handle);
#endif
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  MPU6500 imu = MPU6500_Init(&MPU6500_i2c, GPIO_PIN_RESET);
  logger.FullScreen(&logger);
  logger.Clear(&logger);
  imu.Setup(&imu,
            (MPU6500_Gonfig){
                .AccelRange = 0x00,
                .AccelDLPF = 0x03,
                .AccelFastMode = 0x00,
                .GyroRange = 0x00,
                .GyroDLPF = 0x03,
                .GyroFastMode = 0x00,
                .SampleInterval = 0,
                .CLOCK = 1,
            });
  /*创建姿态传感器实例*/
  imu.CalibrateAHRS(&imu, 500);
  /*校准姿态传感器*/
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  // 开启追踪组件
  DWT->CYCCNT = 0;                                 // 计数器清零
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;             // 开启计数器
  double HCLKFreq = HAL_RCC_GetHCLKFreq();
  uint32_t tick = 0, next = DWT->CYCCNT;
  for (uint32_t i = 0; 1; ++i) {
    tick = next;
    next = DWT->CYCCNT;
    uint32_t delta_ticks = next - tick;
    imu.UpdateAHRS(&imu, (double)delta_ticks / HCLKFreq);
    if (i % 10 == 0) {
      EulerAngles rpy = imu.EulerAngles(&imu);
      logger.Line = 0;
      logger.Column = 0;
      logger.PrintFormat(&logger, "Roll:%f\t", rpy.roll);
      logger.Line = 1;
      logger.Column = 0;
      logger.PrintFormat(&logger, "Pitch:%f\t", rpy.pitch);
      logger.Line = 2;
      logger.Column = 0;
      logger.PrintFormat(&logger, "Yaw:%f\t", rpy.yaw);
    }
  }
}
