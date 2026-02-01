#include "main.h"

#include "I2C.h"
#include "MotorDrive.h"
#include "SSD1306.h"

static inline void MX_GPIO_Init(void) {
}
int main(void) {
  MyInit();
  MX_GPIO_Init();
  I2C_HandleTypeDef hi2c = I2C_HANDLE_SETUP(2);
  I2C_Hardware_Handle i2c_handle = {
      .hi2c = &hi2c,
      .SCL = (PinType){GPIOB, hi2c.Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6},
      .SDA = (PinType){GPIOB, hi2c.Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7},
      .timeout = 400,
  };
  I2C_Hardware_Handle_Setup(&i2c_handle);
  ASSERT(HAL_I2C_Init(&hi2c) == HAL_OK);
  /* 初始化 I2C 句柄 */
  I2C_Device SSD1306_i2c = I2C_Hardware_Init(&i2c_handle);
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  logger.FullScreen(&logger);
  logger.Clear(&logger);
  /* 创建 logger 实例 */
  PinType SpeedPin = (PinType){GPIOA, GPIO_PIN_7};
  PinType BrakePin = (PinType){GPIOA, GPIO_PIN_6};
  MotorDrive motor = MotorDrive_Init((PinType){GPIOB, GPIO_PIN_0}, (PinType){GPIOB, GPIO_PIN_1}, SpeedPin);
  /* 初始化电机驱动 */
  TIM_HandleTypeDef htim1 = TIM_HANDLE_SETUP(1);

  // for (uint32_t i = 0; 1; ++i) {
  while (1) {
    if (HAL_GPIO_ReadPin(BrakePin.Port, BrakePin.Pin) == GPIO_PIN_SET) {
      logger.Line = 0, logger.Column = 0;
      logger.PrintFormat(&logger, "Brake\t");
      motor.brake(&motor);
    } else {
      logger.Line = 0, logger.Column = 0;
      logger.PrintFormat(&logger, "%s\nSpeed:%d\t");
    }
  }
}
