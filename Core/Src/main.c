#include "main.h"

#include "I2C.h"
#include "SSD1306.h"

static I2C_HandleTypeDef *hi2c;

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
}
/* ADC1 初始化代码 */
static void MX_ADC1_Init(void) {
  ADC_ChannelConfTypeDef sConfig = {0};
  /** 配置 ADC 基础参数 */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;  // 开启扫描模式（关键！）
  hadc1.Init.ContinuousConvMode = ENABLE;     // 开启连续转换
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;  // 软件触发
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;        // 右对齐
  hadc1.Init.NbrOfConversion = 2;                    // 转换通道数量为 2
  HAL_ADC_Init(&hadc1);
  /** 配置通道 0: PB0 (对应 ADC_CHANNEL_8) */
  sConfig.Channel = ADC_CHANNEL_8;
  sConfig.Rank = 1;  // 第一个转换
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  HAL_ADC_ConfigChannel(&hadc1, &sConfig);
  /** 配置通道 1: PB1 (对应 ADC_CHANNEL_9) */
  sConfig.Channel = ADC_CHANNEL_9;
  sConfig.Rank = 2;  // 第二个转换
  HAL_ADC_ConfigChannel(&hadc1, &sConfig);
}

int main(void) {
  MyInit();
  MX_GPIO_Init();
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

  while (1) {
  }
}