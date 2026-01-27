#include "main.h"

#include <string.h>

#include "I2C.h"
#include "MPU6500.h"
#include "SSD1306.h"
#include "minmea.h"

#define HARDWARE_I2C
static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_PULLDOWN);
}

void Receive_NMEA0183_Data(UART_HandleTypeDef *huart, uint8_t *data) {
  uint8_t c;
  if (HAL_UART_Receive(huart, &c, 1, 100) != HAL_OK || c != '$') return;
  data[0] = '$';
  uint8_t i = 1;
  while (1) {
    if (HAL_UART_Receive(huart, data + i, 1, 10) != HAL_OK) continue;
    if (data[i] == '\n' && data[i - 1] == '\r') {
      data[i + 1] = '\0';
      return;
    }
    ++i;
  }
}

int main(void) {
  MyInit();
  MX_GPIO_Init();

  // 开启时钟
  __HAL_RCC_USART1_CLK_ENABLE();  // 开启 UART1 时钟
  __HAL_RCC_GPIOA_CLK_ENABLE();   // 开启 PA 端口时钟
  // PA9 -> TX (复用推挽输出)
  AF_PP_PIN_Init(GPIOA, GPIO_PIN_9, GPIO_NOPULL);
  // PA10 -> RX (浮空输入)
  INPUT_PIN_Init(GPIOA, GPIO_PIN_10, GPIO_NOPULL);
  // 配置 UART 参数
  UART_HandleTypeDef huart = {
      .Instance = USART1,
      .Init =
          {
              .BaudRate = 9600,
              .WordLength = UART_WORDLENGTH_8B,
              .StopBits = UART_STOPBITS_1,
              .Parity = UART_PARITY_NONE,
              .Mode = UART_MODE_TX_RX,
              .HwFlowCtl = UART_HWCONTROL_NONE,
              .OverSampling = UART_OVERSAMPLING_16,

          },
  };
  ASSERT(HAL_UART_Init(&huart) == HAL_OK);
  uint8_t NMEA0183_Data[83];

#ifdef HARDWARE_I2C
  I2C_HandleTypeDef hi2c = I2C_HANDLE_SETUP(2);
  I2C_Hardware_Handle i2c_handle = {
      .hi2c = &hi2c,
      .SCL_Port = GPIOB,
      .SCL_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6,
      .SDA_Port = GPIOB,
      .SDA_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7,
      .timeout = 400,
  };
  I2C_Hardware_Handle_Setup(&i2c_handle);
  ASSERT(HAL_I2C_Init(&hi2c) == HAL_OK);
  I2C_Device SSD1306_i2c = I2C_Hardware_Init(&i2c_handle);
  I2C_Device MPU6500_i2c = I2C_Hardware_Init(&i2c_handle);
#else
  __HAL_RCC_GPIOB_CLK_ENABLE();
  I2C_Software_Handle i2c_handle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
      .timeout = 400,
  };
  I2C_Software_Handle_Setup(&i2c_handle);
  HAL_Delay(100);
  /*配置 I2C*/
  I2C_Device SSD1306_i2c = I2C_Software_Init(&i2c_handle);
  I2C_Device MPU6500_i2c = I2C_Software_Init(&i2c_handle);
#endif
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  MPU6500 imu = MPU6500_Init(&MPU6500_i2c, GPIO_PIN_RESET);
  logger.FullScreen(&logger);
  logger.Clear(&logger);
  imu.Setup(&imu,
            (MPU6500_Gonfig){
                .AccelRange = 0x00,
                .AccelDLPF = 0x03,
                .AccelFastMode = 0x00,
                .GyroRange = 0x00,
                .GyroDLPF = 0x03,
                .GyroFastMode = 0x00,
                .SampleInterval = 7,
                .CLOCK = 1,
            });
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  // 开启追踪组件
  DWT->CYCCNT = 0;                                 // 计数器清零
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;             // 开启计数器
  double HCLKFreq = HAL_RCC_GetHCLKFreq();

  while (1) {
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_SET) {
      /*创建姿态传感器实例*/
      imu.CalibrateAHRS(&imu, 500);
      /*校准姿态传感器*/
      uint32_t tick = 0, next = DWT->CYCCNT;
      for (uint32_t i = 0; 1; ++i) {
        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) != GPIO_PIN_SET) break;
        tick = next;
        next = DWT->CYCCNT;
        uint32_t delta_ticks = next - tick;
        imu.UpdateAHRS(&imu, (double)delta_ticks / HCLKFreq);
        if (i % 10 == 0) {
          EulerAngles rpy = imu.EulerAngles(&imu);
          logger.Line = 0;
          logger.Column = 0;
          logger.PrintFormat(&logger, "Roll:%f\t", rpy.roll);
          logger.Line = 1;
          logger.Column = 0;
          logger.PrintFormat(&logger, "Pitch:%f\t", rpy.pitch);
          logger.Line = 2;
          logger.Column = 0;
          logger.PrintFormat(&logger, "Yaw:%f\t", rpy.yaw);
        }
      }
    } else if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET) {
      uint8_t NMEA0183_Data[83];
      for (uint32_t i = 0; 1; ++i) {
        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) != GPIO_PIN_RESET) break;
        Receive_NMEA0183_Data(&huart, NMEA0183_Data);
        if (NMEA0183_Data[0] == '\0') continue;
        enum minmea_sentence_id id = minmea_sentence_id((const char *)NMEA0183_Data, false);
        if (id != MINMEA_SENTENCE_RMC) goto next;
        struct minmea_sentence_rmc frame;
        if (!minmea_parse_rmc(&frame, (const char *)NMEA0183_Data)) goto next;
        if (!frame.valid) {
          uint8_t i;
          for (i = 0; NMEA0183_Data[i] != '\r'; ++i);
          NMEA0183_Data[i] = '\t';
          logger.PrintFormat(&logger, "Invalid\t\n%s", NMEA0183_Data);
          goto next;
        };
        // --- 解析经纬度 ---
        // minmea_tocoord 自动处理度分秒到十进制度的转换
        float lat = minmea_tocoord(&frame.latitude);
        float lon = minmea_tocoord(&frame.longitude);
        logger.Line = 0;
        logger.Column = 0;
        logger.PrintFormat(&logger, "L:%f\t\nA:%f\t\n", lat, lon);
        // --- 解析日期和时间 ---
        // 注意：GPS时间是UTC时间，比北京时间(UTC+8)晚8小时
        struct tm time;
        minmea_getdatetime(&time, &frame.date, &frame.time);
        time.tm_hour += 8;
        time_t t = mktime(&time);
        struct tm *bj_time = localtime(&t);
        // 显示日期时间 (UTC)
        logger.PrintFormat(&logger, "%d-%d-%d\t\n", bj_time->tm_year % 100, bj_time->tm_mon + 1, bj_time->tm_mday);
        logger.PrintFormat(&logger,
                           "%c%d:%c%d:%c%d UTC+8\t",
                           bj_time->tm_hour < 10 ? '0' : 0,
                           bj_time->tm_hour,
                           bj_time->tm_min < 10 ? '0' : 0,
                           bj_time->tm_min,
                           bj_time->tm_sec < 10 ? '0' : 0,
                           bj_time->tm_sec);
      next:
        memset(NMEA0183_Data, 0, sizeof(NMEA0183_Data));
      }
    } else {
      logger.Clear(&logger);
      logger.PrintFormat(&logger, "Error");
      HAL_Delay(1000);
      logger.Clear(&logger);
    }
  }
}
