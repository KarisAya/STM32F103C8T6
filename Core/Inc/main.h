#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

void Error_Handler(void);

void SystemClock_Config(void);

void MyInit(void);

void IIC_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin);

void OUTPUT_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin);

void INPUT_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
