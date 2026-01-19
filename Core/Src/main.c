#include "main.h"

#include <stdint.h>

#include "I2C.h"
#include "SSD1306.h"
#include "stm32f1xx_hal_gpio.h"

static inline void I2C_Hardware_GPIO_Init(void) {
  OUTPUT_PIN_Init(GPIOB, GPIO_PIN_4 | GPIO_PIN_5);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
  HAL_Delay(500);  // 等待电压稳定
  __HAL_RCC_I2C1_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

static inline void I2C_Software_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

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
  I2C_Hardware_GPIO_Init();
  I2C_HandleTypeDef hi2c = {0};
  hi2c.Instance = I2C1;
  hi2c.Init.ClockSpeed = 400000;  // 通信频率：100kHz (标准模式)
  hi2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c.Init.OwnAddress1 = 0;
  hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

  I2C_Hardware_Handle handle = {.hi2c = &hi2c,
                                .SCL_Port = GPIOB,
                                .SCL_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6,
                                .SDA_Port = GPIOB,
                                .SDA_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7,
                                .timeout = 142};

  device = I2C_Hardware_Init(&handle);
  if (HAL_I2C_Init(&hi2c) != HAL_OK) {
    Error_Handler();
  }
#else
  I2C_Software_GPIO_Init();
  I2C_Software_Handle handle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
  };
  device = I2C_Software_Init(&handle);
#endif
  SSD1306 oled = SSD1306_Init(&device);
  // I2C_Test(&oled);
  oled.PrintFormat(&oled, "%s%c%dC8T6", "STM32", 'F', 103);
  oled.Column = 3;
  oled.Backspace(&oled, 1);
  oled.PrintChar(&oled, '\n');
  oled.PrintFormat(&oled, "%s%c%dC8T6", "STM32", 'F', 103);
  oled.Column = 6;
  oled.Backspace(&oled, 3);
  oled.PrintFormat(&oled, "\nFlag = ");
  int count = 0;
  uint8_t new_col = 0;
  uint8_t old_col = 0;
  while (1) {
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1);
    oled.Column = 7;
    oled.PrintFormat(&oled, "%X", count--);
    old_col = new_col;
    new_col = oled.Column;
    if (old_col > new_col) {
      oled.Column = old_col;
      oled.Backspace(&oled, old_col - new_col);
    }
    // uint8_t temp = oled.Column;
    // oled.ClearLine(&oled, 3);
    // oled.PrintFormat(&oled, "%d,%d,%d", old_col, new_col, temp);
    // oled.Line = 1;
    // oled.Column = new_col;
    count = count < 0x0D ? 0x12 : count;
    HAL_Delay(1000);
  }
}
