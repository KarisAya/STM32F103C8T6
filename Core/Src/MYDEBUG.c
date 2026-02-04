#include "MYDEBUG.h"

static UART_HandleTypeDef *huart_stdio;
int _write(int file, char *ptr, int len) {
  HAL_UART_Transmit(huart_stdio, (uint8_t *)ptr, len, 0xFFFF);
  return len;
}
void UartSTDIOInit() {
  static UART_HandleTypeDef huart = {0};
  huart_stdio = &huart;
  UART_HANDLE_SETUP(huart_stdio, 2, 9600);
  PinType TX = {GPIOA, huart.Instance == USART1 ? GPIO_PIN_9 : GPIO_PIN_2};
  PinType RX = {GPIOA, huart.Instance == USART1 ? GPIO_PIN_10 : GPIO_PIN_3};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  AF_PP_PIN_Init(TX, GPIO_NOPULL);  // TX (复用推挽输出)
  INPUT_PIN_Init(RX, GPIO_NOPULL);  // RX (复用推挽输出/浮空输入)
}