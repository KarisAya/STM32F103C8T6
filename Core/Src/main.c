#include "main.h"

#include "SSD1306.h"

static void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOC_CLK_ENABLE();
  // OUTPUT_PIN_Init(GPIOC, GPIO_PIN_13);
}
int main(void) {
  MyInit();
  MX_GPIO_Init();
  SSD1306 oled = SSD1306_Init(IIC_Device_Init(GPIOB, GPIO_PIN_12, GPIOB, GPIO_PIN_13));
  oled.i2c.delay = 50;
  oled.PrintFormat(&oled, "STM32F103C8T6");
  while (1) {
  }
}
