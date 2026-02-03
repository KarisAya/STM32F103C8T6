#include "I2C.h"
#include "MotorDrive.h"
#include "SSD1306.h"
#include "main.h"

static I2C_HandleTypeDef *hi2c;
static TIM_HandleTypeDef *htim_encoder;
static TIM_HandleTypeDef *htim_pwm;

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

int main(void) {
  MyInit();
  MX_GPIO_Init();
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
  /* 初始化电机驱动 */
  MotorDrive motor = MotorDrive_Init(
      (PinType){GPIOB, GPIO_PIN_0}, (PinType){GPIOB, GPIO_PIN_1}, (PinType){GPIOA, GPIO_PIN_6}  // TIM3 CH1
  );
  OUTPUT_PP_PIN_Init(motor.IN1, GPIO_NOPULL);
  OUTPUT_PP_PIN_Init(motor.IN2, GPIO_NOPULL);
  AF_PP_PIN_Init(motor.PWM, GPIO_NOPULL);
  /* 初始化占空比计时器 */
  TIM_HandleTypeDef htim3 = {0};
  htim_pwm = &htim3;
  TIM_PWM_HANDLE_SETUP(htim_pwm, 3, 7, 99);
  TIM_PWM_CHANNEL_SETUP(htim_pwm, 1);
  /* 初始化编码器 */
  INPUT_PIN_Init((PinType){GPIOA, GPIO_PIN_0}, GPIO_NOPULL);  // TIM2 CH1
  INPUT_PIN_Init((PinType){GPIOA, GPIO_PIN_1}, GPIO_NOPULL);  // TIM2 CH2
  TIM_HandleTypeDef htim2 = {0};
  htim_encoder = &htim2;
  TIM_ENCODER_HANDLE_SETUP(htim_encoder, 2, 200);
  __HAL_TIM_SET_COUNTER(htim_encoder, 100);

  PinType BrakePin = {GPIOA, GPIO_PIN_7};
  INPUT_PIN_Init(BrakePin, GPIO_PULLUP);
  // for (uint32_t i = 0; 1; ++i) {
  int16_t speed = 0;
  while (1) {
    while (HAL_GPIO_ReadPin(BrakePin.Port, BrakePin.Pin) == GPIO_PIN_SET) {
      logger.Line = 0, logger.Column = 0;
      logger.PrintFormat(&logger, "Brake\t");
      motor.brake(&motor);
      __HAL_TIM_SET_COUNTER(htim_encoder, 100);
    }
    int16_t temp_speed = __HAL_TIM_GET_COUNTER(htim_encoder);
    if ((temp_speed < 50 && speed > 150) || (temp_speed > 150 && speed < 50)) {
      __HAL_TIM_SET_COUNTER(htim_encoder, speed);
    } else {
      speed = temp_speed;
    }
    char *arch;
    if (speed > 100) {
      arch = "->";
      temp_speed = speed - 100;
      motor.forward(&motor);
      __HAL_TIM_SET_COMPARE(htim_pwm, TIM_CHANNEL_1, temp_speed < 15 ? 15 : temp_speed);
    } else if (speed < 100) {
      arch = "<-";
      temp_speed = 100 - speed;
      motor.backward(&motor);
      __HAL_TIM_SET_COMPARE(htim_pwm, TIM_CHANNEL_1, temp_speed < 15 ? 15 : temp_speed);
    } else {
      arch = "||";
      temp_speed = 0;
      motor.stop(&motor);
    }
    logger.Line = 0, logger.Column = 0;
    logger.PrintFormat(&logger, "%s  Speed:%d\t", arch, temp_speed);
  }
}