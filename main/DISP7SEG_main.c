#include "main.h"

#include "DISP7SEG.h"

// clang-format off
#define P01 (PinType){GPIOB, GPIO_PIN_14}
#define P02 (PinType){GPIOB, GPIO_PIN_15}
#define P03 (PinType){GPIOA, GPIO_PIN_8}
#define P04 (PinType){GPIOA, GPIO_PIN_9}
#define P05 (PinType){GPIOA, GPIO_PIN_10}
#define P06 (PinType){GPIOA, GPIO_PIN_11}
#define P07 (PinType){GPIOA, GPIO_PIN_4}
#define P08 (PinType){GPIOA, GPIO_PIN_5}
#define P09 (PinType){GPIOA, GPIO_PIN_6}
#define P10 (PinType){GPIOA, GPIO_PIN_7}
#define P11 (PinType){GPIOB, GPIO_PIN_0}
#define P12 (PinType){GPIOB, GPIO_PIN_1}
// clang-format on
static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_TIM3_CLK_ENABLE();
  HAL_NVIC_SetPriority(TIM3_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(TIM3_IRQn);
}

TIM_HandleTypeDef htim3 = {0};
void TIM3_IRQHandler(void) {
  HAL_TIM_IRQHandler(&htim3);
}

static DISP7SEG disp = {0};
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
  if (htim->Instance == TIM3) {
    disp.Refresh_ISR(&disp);
  }
}

int main(void) {
  MyInit();
  MX_GPIO_Init();
  // 11,7,4,2,1,10,5,3
  disp.A = P11;
  disp.B = P07;
  disp.C = P04;
  disp.D = P02;
  disp.E = P01;
  disp.F = P10;
  disp.G = P05;
  disp.DP = P03;
  disp.DIG[0] = P06;
  disp.DIG[1] = P08;
  disp.DIG[2] = P09;
  disp.DIG[3] = P12;
  disp.DIG_Size = 4;
  DISP7SEG_Init(&disp, GPIO_PIN_SET);
  DISP7SEG_Setup(&disp);
  // 初始化计时器
  {
    htim3.Instance = TIM3;
    htim3.Init.Period = 35;
    htim3.Init.Prescaler = 499;
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    ASSERT(HAL_TIM_Base_Init(&htim3) == HAL_OK);
    TIM_ClockConfigTypeDef sClockConfig = {0};
    sClockConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    ASSERT(HAL_TIM_ConfigClockSource(&htim3, &sClockConfig) == HAL_OK);
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    ASSERT(HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) == HAL_OK);
  }
  HAL_TIM_Base_Start_IT(&htim3);
  for (uint32_t i = 0; 1; ++i) {
    disp.Display(&disp, i);
    HAL_Delay(50);
    if (i % 10 == 0) {
      disp.dot[1] = disp.dot[1] == 0 ? 1 : 0;
    }
  }
}
