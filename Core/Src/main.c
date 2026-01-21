#include "main.h"

#include <stdint.h>

#include "I2C.h"

// 临时
#include "logger.h"
#include "stm32f1xx_hal.h"

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_PULLDOWN);
}
int main(void) {
  MyInit();
  MX_GPIO_Init();
  I2C_Device device;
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

  __HAL_RCC_GPIOB_CLK_ENABLE();
  I2C_Software_Handle softhandle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
      .timeout = 400,
  };
  I2C_Software_Handle_Setup(&softhandle);
  I2C_Device device_soft = I2C_Software_Init(&softhandle);
  logger = SSD1306_Init(&device_soft);
  logger.FullScreen(&logger);
  logger.Clear(&logger);
  uint32_t count = 0;
  while (1) {
    logger.PrintFormat(&logger, "COUNT-%d", ++count);
    HAL_Delay(300);
    logger.ClearLine(&logger, logger.Line);
    // HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
    // SCL_late = HAL_GetTick();
    // while (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12)) ASSERT(SCL_late >= HAL_GetTick() - 1000);
    // SCL_late = HAL_GetTick() - SCL_late;
    // logger.PrintFormat(&logger, "SET-%d:%dms\n", count, SCL_late);
    // logger.Clear(&logger);
    // HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
    // SCL_late = HAL_GetTick();
    // while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12)) ASSERT(SCL_late >= HAL_GetTick() - 1000);
    // SCL_late = HAL_GetTick() - SCL_late;
    // logger.PrintFormat(&logger, "RESET-%d:%dms\n", count, SCL_late);
    // logger.Clear(&logger);
    // count++;
  }
}
