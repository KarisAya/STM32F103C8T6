#include "I2C.h"
#include "SSD1306.h"
#include "main.h"

static I2C_HandleTypeDef *hi2c;
static TIM_HandleTypeDef *htim2;
static TIM_HandleTypeDef *htim3;

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

int main(void) {
  MyInit();
  MX_GPIO_Init();
  I2C_HandleTypeDef hi2c2 = {0};
  hi2c2.Instance = I2C2;
  hi2c2.Init.ClockSpeed = 400000;
  hi2c = &hi2c2;
  I2C_HANDLE_SETUP(hi2c);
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
  AF_PP_PIN_Init((PinType){GPIOA, GPIO_PIN_6}, GPIO_NOPULL);
  /* 初始化占空比计时器 */
  TIM_HandleTypeDef htim_pwm = {0};
  htim_pwm.Instance = TIM3;
  htim_pwm.Init.Prescaler = 79;
  htim_pwm.Init.Period = 1999;
  htim3 = &htim_pwm;
  TIM_PWM_HANDLE_SETUP(htim3);
  /* 初始化编码器 */
  INPUT_PIN_Init((PinType){GPIOA, GPIO_PIN_0}, GPIO_NOPULL);  // TIM2 CH1
  INPUT_PIN_Init((PinType){GPIOA, GPIO_PIN_1}, GPIO_NOPULL);  // TIM2 CH2
  TIM_HandleTypeDef htim_encoder = {0};
  htim_encoder.Instance = TIM2;
  htim_encoder.Init.Prescaler = 0;
  htim_encoder.Init.Period = 180;
  htim2 = &htim_encoder;
  TIM_ENCODER_HANDLE_SETUP(htim2);
  int16_t encoder_val = 90;
  __HAL_TIM_SET_COUNTER(htim2, 90);
  while (1) {
    int16_t temp_encoder_val = __HAL_TIM_GET_COUNTER(htim2);
    if ((temp_encoder_val < 45 && encoder_val > 135) || (temp_encoder_val > 135 && encoder_val < 45)) {
      __HAL_TIM_SET_COUNTER(htim2, encoder_val);
    } else {
      encoder_val = temp_encoder_val;
    }
    logger.Line = 0, logger.Column = 0;
    logger.PrintFormat(&logger, "Angle:%c%d\t", encoder_val < 90 ? '\0' : ' ', encoder_val - 90);
    __HAL_TIM_SET_COMPARE(htim3, TIM_CHANNEL_1, 50 + encoder_val * 20 / 18);
    HAL_Delay(1);
  }
}