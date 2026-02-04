#include "main.h"

#include "I2C.h"
#include "SSD1306.h"
#include "stm32f1xx_hal_adc.h"
#include "stm32f1xx_hal_adc_ex.h"

// #include "MYDEBUG.h"

static I2C_HandleTypeDef *hi2c2;
static DMA_HandleTypeDef *hdma1;
static ADC_HandleTypeDef *hadc1;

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
  I2C_HandleTypeDef hi2c = {0};
  hi2c.Instance = I2C2;
  hi2c.Init.ClockSpeed = 400000;
  hi2c2 = &hi2c;
  I2C_HANDLE_SETUP(hi2c2);
  I2C_Hardware_Handle i2c_handle = {
      .hi2c = hi2c2,
      .SCL = (PinType){GPIOB, hi2c2->Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6},
      .SDA = (PinType){GPIOB, hi2c2->Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7},
      .timeout = 400,
  };
  I2C_Hardware_Handle_Setup(&i2c_handle);
  // --- 初始化 SSD1306 OLED 显示器 ---
  I2C_Device SSD1306_i2c = I2C_Hardware_Init(&i2c_handle);
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  logger.Clear(&logger);
  // --- 初始化 ADC ---
  DMA_HandleTypeDef hdma_adc = {0};
  hdma_adc.Instance = DMA1_Channel1;
  hdma1 = &hdma_adc;
  ADC_HandleTypeDef hadc = {0};
  hadc.Instance = ADC1;
  hadc.Init.NbrOfConversion = 2;
  hadc.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1 = &hadc;
  DMA_ADC_HANDLE_SETUP(hdma1, hadc1);
  {
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = ADC_CHANNEL_8;  // 对应具体的 GPIO 引脚
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;  // 采样时间
    HAL_ADC_ConfigChannel(hadc1, &sConfig);
    sConfig.Channel = ADC_CHANNEL_9;
    sConfig.Rank = ADC_REGULAR_RANK_2;
    HAL_ADC_ConfigChannel(hadc1, &sConfig);
    HAL_ADCEx_Calibration_Start(hadc1);
  }
  static uint16_t adc_vals[2];
  HAL_ADC_Start_DMA(hadc1, (uint32_t *)adc_vals, 2);
  for (uint32_t i = 0; 1; ++i) {
    logger.Line = 0, logger.Column = 0;
    logger.PrintFormat(&logger, "LOOP - %d\t\nCH8: %d\t\nCH9\t: %d", i, adc_vals[0], adc_vals[1]);
  }
}