#include "main.h"

#include "I2C.h"
#include "SSD1306.h"

#define HARDWARE_I2C
static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_NOPULL);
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
#else
  __HAL_RCC_GPIOB_CLK_ENABLE();
  I2C_Software_Handle i2c_handle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_10,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_11,
      .timeout = 400,
  };
  I2C_Software_Handle_Setup(&i2c_handle);
  HAL_Delay(100);
  /*配置 I2C*/
  I2C_Device SSD1306_i2c = I2C_Software_Init(&i2c_handle);
#endif
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  logger.Clear(&logger);
  uint32_t start_tick = HAL_GetTick();
  char bar[] = ">>>>>>>>>>>>>>>>\t";
  for (uint32_t i = 0; 1; ++i) {
    logger.Line = 0;
    logger.Column = 0;
    logger.PrintFormat(&logger, "No.%d\t\n", i);
    uint32_t dt = HAL_GetTick() - start_tick;
    logger.PrintFormat(&logger, "Time: %d\t\n", dt / 1000);
    uint8_t ind = ((dt % 1000) * 16) / 1000;
    char c0 = bar[ind], c1 = bar[ind + 1];
    bar[ind] = '\t';
    bar[ind + 1] = '\0';
    logger.PrintFormat(&logger, bar);
    bar[ind] = c0;
    bar[ind + 1] = c1;
  }
}