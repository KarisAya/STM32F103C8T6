#include "main.h"

#include "I2C.h"
#include "SSD1306.h"

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_PULLDOWN);
}

#define HARDWARE_FLAG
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
  device = I2C_Software_Init(&handle);
#endif
  SSD1306 oled = SSD1306_Init(&device);
  oled.PrintFormat(&oled, "%s%c%dC8T6", "STM32", 'F', 103);
  oled.PrintFormat(&oled, "\nFlag = ");
  // oled.FullScreen(&oled);
  uint32_t count = 0;
  uint8_t new_col = 0;
  uint8_t old_col = 0;
  while (1) {
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1);
    oled.Column = 7;
    oled.PrintFormat(&oled, "%X", count++);
    old_col = new_col;
    new_col = oled.Column;
    if (old_col > new_col) {
      oled.Column = old_col;
      oled.Backspace(&oled, old_col - new_col);
    }
  }
}
