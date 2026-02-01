#include "main.h"

static void Loop_Delay(uint32_t loop) {
  for (uint32_t i = 0; i < loop; ++i) {
    for (uint32_t i = 0; i < 1200; ++i) {
      __NOP();
    }
  }
}

void Error_Handler(void) {
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  PIN_TYPE ErrorLED = {GPIOC, GPIO_PIN_13};
  OUTPUT_PP_PIN_Init(ErrorLED, GPIO_NOPULL);
  HAL_GPIO_WritePin(ErrorLED.Port, ErrorLED.Pin, GPIO_PIN_SET);
  while (1) {
    HAL_GPIO_TogglePin(ErrorLED.Port, ErrorLED.Pin);
    Loop_Delay(1000);
    HAL_GPIO_TogglePin(ErrorLED.Port, ErrorLED.Pin);
    Loop_Delay(500);
    HAL_GPIO_TogglePin(ErrorLED.Port, ErrorLED.Pin);
    Loop_Delay(250);
    HAL_GPIO_TogglePin(ErrorLED.Port, ErrorLED.Pin);
    Loop_Delay(250);
    HAL_GPIO_TogglePin(ErrorLED.Port, ErrorLED.Pin);
    Loop_Delay(250);
    HAL_GPIO_TogglePin(ErrorLED.Port, ErrorLED.Pin);
    Loop_Delay(1000);
  }
  /* USER CODE END Error_Handler_Debug */
}
void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK) {
    Error_Handler();
  }
}

void MyInit(void) {
  HAL_Init();
  SystemClock_Config();
}

void OUTPUT_PP_PIN_Init(PIN_TYPE Pin, uint32_t Pull) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin.Pin,
      .Mode = GPIO_MODE_OUTPUT_PP,
      .Pull = Pull,
      .Speed = GPIO_SPEED_FREQ_LOW,
  };
  HAL_GPIO_Init(Pin.Port, &GPIO_InitStruct);
}

void AF_PP_PIN_Init(PIN_TYPE Pin, uint32_t Pull) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin.Pin,
      .Mode = GPIO_MODE_AF_PP,
      .Pull = Pull,
      .Speed = GPIO_SPEED_FREQ_HIGH,
  };
  HAL_GPIO_Init(Pin.Port, &GPIO_InitStruct);
}

void INPUT_PIN_Init(PIN_TYPE Pin, uint32_t Pull) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin.Pin,
      .Mode = GPIO_MODE_INPUT,
      .Pull = Pull,
      .Speed = GPIO_SPEED_FREQ_LOW,
  };
  HAL_GPIO_Init(Pin.Port, &GPIO_InitStruct);
}

void OUTPUT_OD_PIN_Init(PIN_TYPE Pin, uint32_t Pull) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin.Pin,
      .Mode = GPIO_MODE_OUTPUT_OD,
      .Pull = Pull,
      .Speed = GPIO_SPEED_FREQ_HIGH,
  };
  HAL_GPIO_Init(Pin.Port, &GPIO_InitStruct);
}

void AF_OD_PIN_Init(PIN_TYPE Pin, uint32_t Pull) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin.Pin,
      .Mode = GPIO_MODE_AF_OD,
      .Pull = Pull,
      .Speed = GPIO_SPEED_FREQ_HIGH,
  };
  HAL_GPIO_Init(Pin.Port, &GPIO_InitStruct);
}

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line) {
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line
     number, ex: printf("Wrong parameters value: file %s on line %d\r\n", file,
     line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */