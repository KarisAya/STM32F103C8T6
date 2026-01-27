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
  HAL_Delay(500);                                         \
  __HAL_RCC_I2C##X##_CLK_ENABLE();                        \
  __HAL_RCC_GPIOB_CLK_ENABLE()

#define ASSERT(conditon)              \
  do {                                \
    if (!(conditon)) Error_Handler(); \
  } while (0)

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
