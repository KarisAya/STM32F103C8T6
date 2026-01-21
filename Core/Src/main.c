#include "main.h"

#include "I2C.h"
// 临时
#include "logger.h"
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
  for (int i = 0; 1; ++i) {
    logger.PrintFormat(&logger, "COUNT %d", i);
    logger.Column = 0;
  }
}
