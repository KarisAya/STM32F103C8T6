#include "I2C.h"
#include "MotorDrive.h"
#include "SSD1306.h"
#include "main.h"

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_TIM2_CLK_ENABLE();
  __HAL_RCC_TIM3_CLK_ENABLE();
}
int main(void) {
  MyInit();
  MX_GPIO_Init();
  I2C_HandleTypeDef hi2c = I2C_HANDLE_SETUP(2);
  I2C_Hardware_Handle i2c_handle = {
      .hi2c = &hi2c,
      .SCL = (PinType){GPIOB, hi2c.Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6},
      .SDA = (PinType){GPIOB, hi2c.Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7},
      .timeout = 400,
  };
  I2C_Hardware_Handle_Setup(&i2c_handle);
  ASSERT(HAL_I2C_Init(&hi2c) == HAL_OK);
  /* 初始化 I2C 句柄 */
  I2C_Device SSD1306_i2c = I2C_Hardware_Init(&i2c_handle);
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  logger.FullScreen(&logger);
  logger.Clear(&logger);
  /* 创建 logger 实例 */
  MotorDrive motor = MotorDrive_Init(
      (PinType){GPIOB, GPIO_PIN_0}, (PinType){GPIOB, GPIO_PIN_1}, (PinType){GPIOA, GPIO_PIN_6}  // TIM3 CH1
  );
  OUTPUT_PP_PIN_Init(motor.IN1, GPIO_NOPULL);
  OUTPUT_PP_PIN_Init(motor.IN2, GPIO_NOPULL);
  AF_PP_PIN_Init(motor.PWM, GPIO_NOPULL);
  /* 初始化电机驱动 */
  TIM_HandleTypeDef pwm_handle = {0};
  {
    pwm_handle.Instance = TIM3;
    pwm_handle.Init.Prescaler = 8;
    pwm_handle.Init.Period = 99;
    pwm_handle.Init.CounterMode = TIM_COUNTERMODE_UP;
    ASSERT(HAL_TIM_PWM_Init(&pwm_handle) == HAL_OK);
    TIM_OC_InitTypeDef sConfig = {0};
    sConfig.OCMode = TIM_OCMODE_PWM1;
    sConfig.Pulse = 50;
    sConfig.OCPolarity = TIM_OCNPOLARITY_HIGH;
    ASSERT(HAL_TIM_PWM_ConfigChannel(&pwm_handle, &sConfig, TIM_CHANNEL_1) == HAL_OK);
    ASSERT(HAL_TIM_PWM_Start(&pwm_handle, TIM_CHANNEL_1) == HAL_OK);
  } /* 初始化占空比计时器 */
  TIM_HandleTypeDef encoder_handle = {0};
  {
    INPUT_PIN_Init((PinType){GPIOA, GPIO_PIN_0}, GPIO_NOPULL);  // TIM2 CH1
    INPUT_PIN_Init((PinType){GPIOA, GPIO_PIN_1}, GPIO_NOPULL);  // TIM2 CH2
    encoder_handle.Instance = TIM2;
    encoder_handle.Init.Prescaler = 0;
    encoder_handle.Init.Period = 200;
    encoder_handle.Init.CounterMode = TIM_COUNTERMODE_UP;
    encoder_handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    encoder_handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    TIM_Encoder_InitTypeDef sConfig = {0};
    sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
    sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
    sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
    sConfig.IC1Filter = 10;
    sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
    sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
    sConfig.IC2Filter = 10;
    ASSERT(HAL_TIM_Encoder_Init(&encoder_handle, &sConfig) == HAL_OK);
    ASSERT(HAL_TIM_Encoder_Start(&encoder_handle, TIM_CHANNEL_ALL) == HAL_OK);
    __HAL_TIM_SET_COUNTER(&encoder_handle, 100);
  } /* 初始化编码器引脚 */
  PinType BrakePin = {GPIOA, GPIO_PIN_7};
  INPUT_PIN_Init(BrakePin, GPIO_PULLDOWN);
  // for (uint32_t i = 0; 1; ++i) {
  int16_t speed = 0;
  while (1) {
    if (HAL_GPIO_ReadPin(BrakePin.Port, BrakePin.Pin) == GPIO_PIN_SET) {
      logger.Line = 0, logger.Column = 0;
      logger.PrintFormat(&logger, "Brake\t");
      motor.brake(&motor);
      __HAL_TIM_SET_COUNTER(&encoder_handle, 100);
    } else {
      int16_t temp_speed = __HAL_TIM_GET_COUNTER(&encoder_handle);
      if ((temp_speed < 50 && speed > 150) || (temp_speed > 150 && speed < 50)) {
        __HAL_TIM_SET_COUNTER(&encoder_handle, speed);
      } else {
        speed = temp_speed;
      }
      char* arch;
      if (speed > 100) {
        arch = "->";
        temp_speed = speed - 100;
        motor.forward(&motor);
        __HAL_TIM_SET_COMPARE(&pwm_handle, TIM_CHANNEL_1, temp_speed < 15 ? 15 : temp_speed);
      } else if (speed < 100) {
        arch = "<-";
        temp_speed = 100 - speed;
        motor.backward(&motor);
        __HAL_TIM_SET_COMPARE(&pwm_handle, TIM_CHANNEL_1, temp_speed < 15 ? 15 : temp_speed);
      } else {
        arch = "||";
        temp_speed = 0;
        motor.stop(&motor);
      }
      logger.Line = 0, logger.Column = 0;
      logger.PrintFormat(&logger, "%s  Speed:%d\t", arch, temp_speed);
    }
  }
}
