#include "main.h"

#include <stdint.h>
#include <string.h>
#include <sys/types.h>

#include "I2C.h"
#include "SSD1306.h"
#include "minmea.h"
#include "stm32f1xx_hal.h"

// #define HARDWARE_I2C
static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_NOPULL);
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

  UART_HandleTypeDef huart = UART_HANDLE_SETUP(1, 9600);
  // TX (复用推挽输出)
  AF_PP_PIN_Init(GPIOA, huart.Instance == USART2 ? GPIO_PIN_9 : GPIO_PIN_2, GPIO_NOPULL);
  // RX (浮空输入)
  INPUT_PIN_Init(GPIOA, huart.Instance == USART2 ? GPIO_PIN_10 : GPIO_PIN_3, GPIO_NOPULL);
  ASSERT(HAL_UART_Init(&huart) == HAL_OK);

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
#else
  __HAL_RCC_GPIOB_CLK_ENABLE();
  I2C_Software_Handle i2c_handle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_10,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_11,
      .timeout = 400,
  };
  I2C_Software_Handle_Setup(&i2c_handle);
  HAL_Delay(100);
  /*配置 I2C*/
  I2C_Device SSD1306_i2c = I2C_Software_Init(&i2c_handle);
#endif
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  logger.FullScreen(&logger);
  logger.Clear(&logger);
  uint8_t NMEA0183_Data[83];
  struct tm time = {0};
  time.tm_year = 126;
  float lat = 0, lon = 0;
  uint32_t currrent_tick = HAL_GetTick();
  uint32_t tick = 0;
  for (uint32_t i = 0; 1; ++i) {
    logger.Line = 0;
    logger.Column = 0;
    logger.PrintFormat(&logger, "L:%f\t\nA:%f\t\n", lat, lon);
    // --- 解析日期和时间 ---
    // 注意：GPS时间是UTC时间，比北京时间(UTC+8)晚8小时
    time_t t = mktime(&time) + 8 * 3600 + (tick - currrent_tick) / 1000;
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

    Receive_NMEA0183_Data(&huart, NMEA0183_Data);
    if (NMEA0183_Data[0] == '\0') continue;
    enum minmea_sentence_id id = minmea_sentence_id((const char *)NMEA0183_Data, false);
    if (id != MINMEA_SENTENCE_RMC) goto next;
    struct minmea_sentence_rmc frame;
    if (!minmea_parse_rmc(&frame, (const char *)NMEA0183_Data)) goto next;
    if (!frame.valid) goto next;
    // --- 解析经纬度 ---
    // minmea_tocoord 自动处理度分秒到十进制度的转换
    lat = minmea_tocoord(&frame.latitude);
    lon = minmea_tocoord(&frame.longitude);
    minmea_getdatetime(&time, &frame.date, &frame.time);
    currrent_tick = HAL_GetTick();
  next:
    tick = HAL_GetTick();
    memset(NMEA0183_Data, 0, sizeof(NMEA0183_Data));
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) != GPIO_PIN_RESET) break;
  }
}