#include "MYDEBUG.h"

static UART_HandleTypeDef *huart_stdio;
int _write(int file, char *ptr, int len) {
  HAL_UART_Transmit(huart_stdio, (uint8_t *)ptr, len, 0xFFFF);
  return len;
}
void UartSTDIOInit(USART_TypeDef *Instance) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  PinType TX, RX;
  if (Instance == USART1) {
    __HAL_RCC_USART1_IS_CLK_ENABLED();
    TX = (PinType){GPIOA, GPIO_PIN_9};
    RX = (PinType){GPIOA, GPIO_PIN_10};
  } else {
    __HAL_RCC_USART2_IS_CLK_ENABLED();
    TX = (PinType){GPIOA, GPIO_PIN_2};
    RX = (PinType){GPIOA, GPIO_PIN_3};
  }
  AF_PP_PIN_Init(TX, GPIO_NOPULL);  // TX (复用推挽输出)
  INPUT_PIN_Init(RX, GPIO_NOPULL);  // RX (复用推挽输出/浮空输入)
  static UART_HandleTypeDef huart = {0};
  huart.Instance = Instance;
  huart.Init.BaudRate = 9600;
  huart_stdio = &huart;
  UART_HANDLE_SETUP(huart_stdio);
}