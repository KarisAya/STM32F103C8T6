#include "main.h"

#include <stdint.h>

#include "I2C.h"

// #include "MYDEBUG.h"
#include "SSD1306.h"
#include "stm32f1xx_hal_rcc.h"

static I2C_HandleTypeDef *hi2c;
static ADC_HandleTypeDef *hadc;
static DMA_HandleTypeDef *hdma_adc;
static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();
  __HAL_RCC_ADC1_CLK_ENABLE();
}

int main(void) {
  MyInit();
  MX_GPIO_Init();
  // UartSTDIOInit();
  HAL_Delay(100);
  I2C_HandleTypeDef hi2c2 = {0};
  hi2c = &hi2c2;
  I2C_HANDLE_SETUP(hi2c, 2);
  I2C_Hardware_Handle i2c_handle = {
      .hi2c = hi2c,
      .SCL = (PinType){GPIOB, hi2c->Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6},
      .SDA = (PinType){GPIOB, hi2c->Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7},
      .timeout = 400,
  };
  I2C_Hardware_Handle_Setup(&i2c_handle);
  // --- 初始化 SSD1306 OLED 显示器 ---
  I2C_Device SSD1306_i2c = I2C_Hardware_Init(&i2c_handle);
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  logger.Clear(&logger);
  // --- 初始化 ADC ---
  ADC_HandleTypeDef hadc1 = {0};
  hadc = &hadc1;
  DMA_HandleTypeDef hdma1 = {0};
  hdma_adc = &hdma1;
  {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    // 配置 ADC 引脚 PB0 和 PB1
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    hdma1.Instance = DMA1_Channel1;
    hdma1.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma1.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma1.Init.MemInc = DMA_MINC_ENABLE;
    hdma1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma1.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    hdma1.Init.Mode = DMA_CIRCULAR;
    hdma1.Init.Priority = DMA_PRIORITY_HIGH;
    hdma1.Parent = hadc;
    ASSERT(HAL_DMA_Init(hdma_adc) == HAL_OK);
    hadc1.Instance = ADC1;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
    hadc1.Init.NbrOfConversion = 2;
    hadc1.Init.ContinuousConvMode = ENABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.DMA_Handle = hdma_adc;
    ASSERT(HAL_ADC_Init(hadc) == HAL_OK);
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = ADC_CHANNEL_8;  // 对应具体的 GPIO 引脚
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;  // 采样时间
    HAL_ADC_ConfigChannel(hadc, &sConfig);
    sConfig.Channel = ADC_CHANNEL_9;
    sConfig.Rank = ADC_REGULAR_RANK_2;
    HAL_ADC_ConfigChannel(hadc, &sConfig);
    HAL_ADCEx_Calibration_Start(hadc);
  }
  static uint16_t adc_vals[2];
  HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_vals, 2);
  // while (1) {
  for (uint32_t i = 0; 1; ++i) {
    logger.Line = 0, logger.Column = 0;
    logger.PrintFormat(&logger, "LOOP - %d\t\nCH8: %d\t\nCH9: %d", i, adc_vals[0], adc_vals[1]);
    HAL_Delay(100);
  }
}