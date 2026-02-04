#include <string.h>

#include "I2C.h"
#include "SSD1306.h"
#include "main.h"
#include "minmea.h"

static I2C_HandleTypeDef *hi2c2;
static UART_HandleTypeDef *huart2;

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_I2C2_CLK_ENABLE();
  __HAL_RCC_USART2_CLK_ENABLE();
}

void Receive_NMEA0183_Data(UART_HandleTypeDef *huart, uint8_t *data) {
  uint8_t c;
  if (HAL_UART_Receive(huart, &c, 1, 100) != HAL_OK || c != '$') return;
  data[0] = '$';
  uint8_t i = 1;
  while (1) {
    if (HAL_UART_Receive(huart, data + i, 1, 100) != HAL_OK) continue;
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
  logger.PrintFormat(&logger, "UTC+8");
  UART_HandleTypeDef huart = {0};
  huart.Instance = USART2;
  huart.Init.BaudRate = 9600;
  huart2 = &huart;
  UART_HANDLE_SETUP(huart2);
  AF_PP_PIN_Init((PinType){GPIOA, huart2->Instance == USART1 ? GPIO_PIN_9 : GPIO_PIN_2},
                 GPIO_NOPULL);  // TX (复用推挽输出)
  INPUT_PIN_Init((PinType){GPIOA, huart2->Instance == USART1 ? GPIO_PIN_10 : GPIO_PIN_3},
                 GPIO_NOPULL);  // RX (复用推挽输出/浮空输入)
  // --- 主循环 ---

  uint8_t NMEA0183_Data[83];
  static struct tm time = {.tm_year = 126};
  float lat = 0, lon = 0;
  // for (uint32_t i = 0; 1; ++i) {
  while (1) {
    // logger.Line = 0, logger.Column = 0;
    // logger.PrintFormat(&logger, "loop:%d", i);
    Receive_NMEA0183_Data(huart2, NMEA0183_Data);
    if (NMEA0183_Data[0] == '\0') continue;
    if (minmea_sentence_id((const char *)NMEA0183_Data, false) != MINMEA_SENTENCE_RMC) goto next;
    struct minmea_sentence_rmc frame;
    if (!minmea_parse_rmc(&frame, (const char *)NMEA0183_Data)) goto next;
    minmea_getdatetime(&time, &frame.date, &frame.time);
    if (frame.valid) {
      // --- 解析经纬度 ---
      // minmea_tocoord 自动处理度分秒到十进制度的转换
      lat = minmea_tocoord(&frame.latitude);
      lon = minmea_tocoord(&frame.longitude);
    };
    logger.Line = 1, logger.Column = 0;
    logger.PrintFormat(&logger, "%f%c", lat, lat > 0 ? 'N' : 'S');
    logger.Column = 8;
    logger.PrintFormat(&logger, "%f%c\n", lon, lon > 0 ? 'E' : 'W');
    // --- 解析日期和时间 ---
    // 注意：GPS时间是UTC时间，比北京时间(UTC+8)晚8小时
    time_t t = mktime(&time) + 8 * 3600;
    struct tm *bj_time = localtime(&t);
    // 显示日期时间 (UTC)
    logger.PrintFormat(&logger,
                       "%c%d-%c%d-%c%d\t\n",
                       bj_time->tm_year < 10 ? '0' : 0,
                       bj_time->tm_year % 100,
                       bj_time->tm_mon <= 10 ? '0' : 0,
                       bj_time->tm_mon + 1,
                       bj_time->tm_mday < 10 ? '0' : 0,
                       bj_time->tm_mday);
    logger.PrintFormat(&logger,
                       "%c%d:%c%d:%c%d\t",
                       bj_time->tm_hour < 10 ? '0' : 0,
                       bj_time->tm_hour,
                       bj_time->tm_min < 10 ? '0' : 0,
                       bj_time->tm_min,
                       bj_time->tm_sec < 10 ? '0' : 0,
                       bj_time->tm_sec);
  next:
    memset(NMEA0183_Data, 0, sizeof NMEA0183_Data);
  }
}