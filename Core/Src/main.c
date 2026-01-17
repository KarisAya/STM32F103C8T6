#include "main.h"

#include <stdint.h>

#include "SSD1306.h"


static void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  OUTPUT_PIN_Init(GPIOC, GPIO_PIN_13);
}

static void EmptyDelay(int16_t us) {};

int main(void) {
  MyInit();
  MX_GPIO_Init();
  SSD1306 oled = SSD1306_Init(IIC_Device_Init(GPIOB, GPIO_PIN_12, GPIOB, GPIO_PIN_13));
  oled.i2c.IIC_DELAY = EmptyDelay;
  oled.PrintFormat(&oled, "%s%c%dC8T6\n", "STM32", 'F', 103);
  uint8_t Flag = 0;
  while (1) {
    // HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    oled.PrintFormat(&oled, "Flag=%X", Flag++);
    HAL_Delay(200);
    oled.ClearLine(&oled, oled.Line);
  }
}
