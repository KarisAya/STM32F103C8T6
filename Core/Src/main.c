#include "main.h"

#include "I2C.h"
#include "SSD1306.h"
static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_NOPULL);
}
int main(void) {
  MyInit();
  MX_GPIO_Init();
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
  /* 初始化 I2C 句柄 */
  I2C_Device SSD1306_i2c = I2C_Hardware_Init(&i2c_handle);
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  logger.FullScreen(&logger);
  logger.Clear(&logger);
  /* 创建 logger 实例 */
  for (uint32_t i = 0; 1; ++i) {
  }
}