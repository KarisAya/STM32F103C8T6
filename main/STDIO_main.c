#include <stdio.h>

#include "main.h"

static UART_HandleTypeDef *huart_stdio = {0};
int _write(int file, char *ptr, int len) {
  HAL_UART_Transmit(huart_stdio, (uint8_t *)ptr, len, 0xFFFF);
  return len;
}
void UartSTDIOInit() {
  static UART_HandleTypeDef huart = UART_HANDLE_SETUP(2, 9600);
  PinType TX = {GPIOA, huart.Instance == USART1 ? GPIO_PIN_9 : GPIO_PIN_2};
  PinType RX = {GPIOA, huart.Instance == USART1 ? GPIO_PIN_10 : GPIO_PIN_3};
  huart_stdio = &huart;
  AF_PP_PIN_Init(TX, GPIO_NOPULL);  // TX (复用推挽输出)
  INPUT_PIN_Init(RX, GPIO_NOPULL);  // RX (复用推挽输出/浮空输入)
  ASSERT(HAL_UART_Init(huart_stdio) == HAL_OK);
}

int main(void) {
  MyInit();
  UartSTDIOInit();
  for (int i = 0; 1; ++i) {
    printf("Hello World - %d\n", i);
    HAL_Delay(1000);
  }
}