#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"  // IWYU pragma: keep

void Error_Handler(void);

void SystemClock_Config(void);

void MyInit(void);

void INPUT_PIN_Init(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Pull);

void OUTPUT_PP_PIN_Init(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Pull);

void AF_PP_PIN_Init(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Pull);

void OUTPUT_OD_PIN_Init(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Pull);

void AF_OD_PIN_Init(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Pull);

/// 启用硬件 I2C 总线端口的初始化
#define I2C_HANDLE_SETUP(X)                               \
  {                                                       \
      .Instance = I2C##X,                                 \
      .Init =                                             \
          {                                               \
              .ClockSpeed = 400000,                       \
              .DutyCycle = I2C_DUTYCYCLE_2,               \
              .OwnAddress1 = 0,                           \
              .AddressingMode = I2C_ADDRESSINGMODE_7BIT,  \
              .DualAddressMode = I2C_DUALADDRESS_DISABLE, \
              .GeneralCallMode = I2C_GENERALCALL_DISABLE, \
              .NoStretchMode = I2C_NOSTRETCH_DISABLE,     \
          },                                              \
  };                                                      \
  HAL_Delay(100);                                         \
  __HAL_RCC_I2C##X##_CLK_ENABLE();                        \
  __HAL_RCC_GPIOB_CLK_ENABLE()

/// 配置 UART 外设句柄
#define UART_HANDLE_SETUP(X, baudrate)              \
  {                                                 \
      .Instance = USART##X,                         \
      .Init =                                       \
          {                                         \
              .BaudRate = baudrate,                 \
              .WordLength = UART_WORDLENGTH_8B,     \
              .StopBits = UART_STOPBITS_1,          \
              .Parity = UART_PARITY_NONE,           \
              .Mode = UART_MODE_TX_RX,              \
              .HwFlowCtl = UART_HWCONTROL_NONE,     \
              .OverSampling = UART_OVERSAMPLING_16, \
          },                                        \
  };                                                \
  HAL_Delay(100);                                   \
  __HAL_RCC_USART##X##_CLK_ENABLE();                \
  __HAL_RCC_GPIOA_CLK_ENABLE()

#define ASSERT(conditon)              \
  do {                                \
    if (!(conditon)) Error_Handler(); \
  } while (0)

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
