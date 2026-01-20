#include "main.h"

#include "I2C.h"

// 临时
#include "logger.h"

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_PULLDOWN);
}

// #define HARDWARE_FLAG
int main(void) {
  MyInit();
  MX_GPIO_Init();
  I2C_Device device;
#ifdef HARDWARE_FLAG
  I2C_HandleTypeDef hi2c = I2C_HANDLE_SETUP(2);
  I2C_Hardware_Handle handle = {
      .hi2c = &hi2c,
      .SCL_Port = GPIOB,
      .SCL_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6,
      .SDA_Port = GPIOB,
      .SDA_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7,
      .timeout = 400,
  };
  device = I2C_Hardware_Init(&handle);
  ASSERT(HAL_I2C_Init(&hi2c) == HAL_OK);
#else
  __HAL_RCC_GPIOB_CLK_ENABLE();
  I2C_Software_Handle handle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
  };
  I2C_Software_Handle_Setup(&handle);
  device = I2C_Software_Init(&handle);
#endif
  logger_init(&device);
  logger.FullScreen(&logger);
  logger.PrintFormat(&logger, "Hello World!");
  while (1) {
  }
}
