#include "I2C.h"
#include "MPU6500.h"
#include "SSD1306.h"
#include "main.h"

static I2C_HandleTypeDef *hi2c;
static TIM_HandleTypeDef *htim_pwm;

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

int main(void) {
  MyInit();
  MX_GPIO_Init();
  HAL_Delay(100);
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
  /* 初始化占空比计时器 */
  AF_PP_PIN_Init((PinType){GPIOA, GPIO_PIN_6}, GPIO_NOPULL);
  TIM_HandleTypeDef htim3 = {0};
  htim_pwm = &htim3;
  TIM_PWM_HANDLE_SETUP(htim_pwm, 3, 79, 1999);
  TIM_PWM_CHANNEL_SETUP(htim_pwm, 1);
  // TIM_PWM_HANDLE_SETUP(htim_pwm, 3, 7, 1999);
  // __HAL_TIM_SET_COMPARE(htim_pwm, TIM_CHANNEL_1, 1000);
  /* 创建姿态传感器实例 */
  I2C_Device MPU6500_i2c = I2C_Hardware_Init(&i2c_handle);
  MPU6500 imu = MPU6500_Init(&MPU6500_i2c, GPIO_PIN_RESET);
  imu.Setup(&imu,
            (MPU6500_Config){
                .AccelRange = 0x00,
                .AccelDLPF = 0x03,
                .AccelFastMode = 0x00,
                .GyroRange = 0x00,
                .GyroDLPF = 0x03,
                .GyroFastMode = 0x00,
                .SampleInterval = 7,
                .CLOCK = 1,
            });
  /*校准姿态传感器*/
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  // 开启追踪组件
  DWT->CYCCNT = 0;                                 // 计数器清零
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;             // 开启计数器
  double HCLKFreq = HAL_RCC_GetHCLKFreq();
  logger.PrintFormat(&logger, "Calibrating...");
  imu.CalibrateAHRS(&imu, 500);
  logger.Clear(&logger);
  uint32_t tick = 0, next = DWT->CYCCNT;
  for (uint32_t i = 0; 1; ++i) {
    tick = next;
    next = DWT->CYCCNT;
    uint32_t delta_ticks = next - tick;
    imu.UpdateAHRS(&imu, (double)delta_ticks / HCLKFreq);
    if (i % 10 == 0) {
      EulerAngles rpy = imu.EulerAngles(&imu);
      logger.Line = 0, logger.Column = 0;
      logger.PrintFormat(&logger,
                         "Roll :%c%f\t\nPitch:%c%f\t\nYaw  :%c%f\t",
                         rpy.roll > 0 ? ' ' : '\0',
                         rpy.roll,
                         rpy.pitch > 0 ? ' ' : '\0',
                         rpy.pitch,
                         rpy.yaw > 0 ? ' ' : '\0',
                         rpy.yaw);
      uint32_t val = (360 - (uint32_t)(rpy.yaw + 180) + 90) % 180;
      logger.Line = 3, logger.Column = 0;
      logger.PrintFormat(&logger, "val  : %d\t", val);
      __HAL_TIM_SET_COMPARE(htim_pwm, TIM_CHANNEL_1, 50 + val * 20 / 18);
    }
  }
}