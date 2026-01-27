#include "main.h"

#include "I2C.h"
#include "SSD1306.h"

#define HARDWARE_I2C
static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  INPUT_PIN_Init(GPIOB, GPIO_PIN_1, GPIO_PULLDOWN);
}

// 定义串口句柄
UART_HandleTypeDef huart1;

void UART1_Init(uint32_t baudrate) {
  // 1. 开启时钟
  __HAL_RCC_USART1_CLK_ENABLE();  // 开启 UART1 时钟
  __HAL_RCC_GPIOA_CLK_ENABLE();   // 开启 PA 端口时钟
  // 2. 配置 GPIO 针脚
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  // PA9 -> TX (复用推挽输出)
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  // PA10 -> RX (浮空输入或上拉输入)
  GPIO_InitStruct.Pin = GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  // 3. 配置 UART 参数
  huart1.Instance = USART1;
  huart1.Init.BaudRate = baudrate;                  // 波特率 (如 9600 或 115200)
  huart1.Init.WordLength = UART_WORDLENGTH_8B;      // 8位数据位
  huart1.Init.StopBits = UART_STOPBITS_1;           // 1位停止位
  huart1.Init.Parity = UART_PARITY_NONE;            // 无校验
  huart1.Init.Mode = UART_MODE_TX_RX;               // 收发模式
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;      // 无硬件流控
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;  // 16倍过采样
  if (HAL_UART_Init(&huart1) != HAL_OK) {
    Error_Handler();
  }
}

int main(void) {
  MyInit();
  MX_GPIO_Init();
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
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
      .timeout = 400,
  };
  I2C_Software_Handle_Setup(&i2c_handle);
  HAL_Delay(100);
  /*配置 I2C*/
  I2C_Device SSD1306_i2c = I2C_Software_Init(&i2c_handle);
#endif
  SSD1306 logger = SSD1306_Init(&SSD1306_i2c);
  uint8_t NMEA0183_Data[83];
  UART1_Init(9600);
  for (uint32_t i = 0; 1; ++i) {
    uint8_t temp_char;
    __HAL_UART_CLEAR_OREFLAG(&huart1);
    if (HAL_UART_Receive(&huart1, &temp_char, 1, 100) == HAL_OK) {
      if (temp_char == '$') {
        NMEA0183_Data[0] = '$';
        uint8_t i = 1;
        while (i < 82) {
          if (HAL_UART_Receive(&huart1, &NMEA0183_Data[i], 1, 10) == HAL_OK) {
            if (NMEA0183_Data[i] == '\n') break;  // 收到换行，一条完整 NMEA 结束
            i++;
          }
        }
        NMEA0183_Data[i + 1] = '\0';  // 封口字符串
        logger.PrintFormat(&logger, "$s", (char*)NMEA0183_Data);
        HAL_Delay(1000);
        logger.Clear(&logger);
      }
    }
  }
}
