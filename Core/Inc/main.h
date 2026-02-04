#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"  // IWYU pragma: keep

void Error_Handler(void);

void SystemClock_Config(void);

void MyInit(void);

typedef struct {
  GPIO_TypeDef *Port;
  uint32_t Pin;
} PinType;

void INPUT_PIN_Init(PinType Pin, uint32_t Pull);

void OUTPUT_PP_PIN_Init(PinType Pin, uint32_t Pull);

void AF_PP_PIN_Init(PinType Pin, uint32_t Pull);

void OUTPUT_OD_PIN_Init(PinType Pin, uint32_t Pull);

void AF_OD_PIN_Init(PinType Pin, uint32_t Pull);

/// 启用硬件 I2C 总线端口的初始化
#define I2C_HANDLE_SETUP(HANDLE)                              \
  do {                                                        \
    (HANDLE)->Init.DutyCycle = I2C_DUTYCYCLE_2;               \
    (HANDLE)->Init.OwnAddress1 = 0;                           \
    (HANDLE)->Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;  \
    (HANDLE)->Init.DualAddressMode = I2C_DUALADDRESS_DISABLE; \
    (HANDLE)->Init.GeneralCallMode = I2C_GENERALCALL_DISABLE; \
    (HANDLE)->Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;     \
    ASSERT(HAL_I2C_Init(HANDLE) == HAL_OK);                   \
  } while (0)

/// 配置 UART 外设句柄
#define UART_HANDLE_SETUP(HANDLE)                       \
  do {                                                  \
    (HANDLE)->Init.WordLength = UART_WORDLENGTH_8B;     \
    (HANDLE)->Init.StopBits = UART_STOPBITS_1;          \
    (HANDLE)->Init.Parity = UART_PARITY_NONE;           \
    (HANDLE)->Init.Mode = UART_MODE_TX_RX;              \
    (HANDLE)->Init.HwFlowCtl = UART_HWCONTROL_NONE;     \
    (HANDLE)->Init.OverSampling = UART_OVERSAMPLING_16; \
    ASSERT(HAL_UART_Init(HANDLE) == HAL_OK);            \
  } while (0)

/// 配置 TIM 编码器句柄
#define TIM_ENCODER_HANDLE_SETUP(HANDLE)                              \
  do {                                                                \
    (HANDLE)->Init.CounterMode = TIM_COUNTERMODE_UP;                  \
    TIM_Encoder_InitTypeDef sConfig = {0};                            \
    sConfig.EncoderMode = TIM_ENCODERMODE_TI12;                       \
    sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;                      \
    sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;                  \
    sConfig.IC1Prescaler = TIM_ICPSC_DIV1;                            \
    sConfig.IC1Filter = 10;                                           \
    sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;                      \
    sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;                  \
    sConfig.IC2Prescaler = TIM_ICPSC_DIV1;                            \
    sConfig.IC2Filter = 10;                                           \
    ASSERT(HAL_TIM_Encoder_Init(HANDLE, &sConfig) == HAL_OK);         \
    ASSERT(HAL_TIM_Encoder_Start(HANDLE, TIM_CHANNEL_ALL) == HAL_OK); \
  } while (0)

/// 配置 TIM PWM 句柄
#define TIM_PWM_HANDLE_SETUP(HANDLE)                 \
  do {                                               \
    (HANDLE)->Init.CounterMode = TIM_COUNTERMODE_UP; \
    ASSERT(HAL_TIM_PWM_Init(HANDLE) == HAL_OK);      \
  } while (0)

/// 配置 TIM PWM 通道
#define TIM_PWM_CHANNEL_SETUP(HANDLE, CHANNEL)                              \
  do {                                                                      \
    TIM_OC_InitTypeDef sConfig = {0};                                       \
    sConfig.OCMode = TIM_OCMODE_PWM1;                                       \
    sConfig.OCPolarity = TIM_OCPOLARITY_HIGH;                               \
    ASSERT(HAL_TIM_PWM_ConfigChannel(HANDLE, &sConfig, CHANNEL) == HAL_OK); \
    ASSERT(HAL_TIM_PWM_Start(HANDLE, CHANNEL) == HAL_OK);                   \
  } while (0)

#define DMA_ADC_HANDLE_SETUP(DMA_HANDLE, ADC_HANDLE)                  \
  do {                                                                \
    (DMA_HANDLE)->Init.Direction = DMA_PERIPH_TO_MEMORY;              \
    (DMA_HANDLE)->Init.PeriphInc = DMA_PINC_DISABLE;                  \
    (DMA_HANDLE)->Init.MemInc = DMA_MINC_ENABLE;                      \
    (DMA_HANDLE)->Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD; \
    (DMA_HANDLE)->Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;    \
    (DMA_HANDLE)->Init.Mode = DMA_CIRCULAR;                           \
    (DMA_HANDLE)->Init.Priority = DMA_PRIORITY_HIGH;                  \
    (DMA_HANDLE)->Parent = ADC_HANDLE;                                \
    (ADC_HANDLE)->Init.DataAlign = ADC_DATAALIGN_RIGHT;               \
    (ADC_HANDLE)->Init.ContinuousConvMode = ENABLE;                   \
    (ADC_HANDLE)->Init.DiscontinuousConvMode = DISABLE;               \
    (ADC_HANDLE)->DMA_Handle = DMA_HANDLE;                            \
    ASSERT(HAL_DMA_Init(DMA_HANDLE) == HAL_OK);                       \
    ASSERT(HAL_ADC_Init(ADC_HANDLE) == HAL_OK);                       \
  } while (0)

#define ASSERT(conditon)              \
  do {                                \
    if (!(conditon)) Error_Handler(); \
  } while (0)

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
