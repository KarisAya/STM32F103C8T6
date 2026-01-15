#include "main.h"
#include "stm32f1xx_hal_gpio.h"

static void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOC_CLK_ENABLE();
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
  GPIO_InitTypeDef GPIO_InitStruct = {.Pin = GPIO_PIN_13,
                                      .Mode = GPIO_MODE_OUTPUT_PP,
                                      .Pull = GPIO_NOPULL,
                                      .Speed = GPIO_SPEED_FREQ_LOW};
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}
int main(void) {
  MyInit();
  MX_GPIO_Init();
  while (1) {
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    HAL_Delay(500);
  }
}
