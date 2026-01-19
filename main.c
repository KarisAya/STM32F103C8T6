#include "I2C.h"
#include "SSD1306.h"
#include "main.h"


static inline void I2C_Hardware_GPIO_Init(void) {
  OUTPUT_PIN_Init(GPIOB, GPIO_PIN_4 | GPIO_PIN_5);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
  HAL_Delay(500);  // 等待电压稳定
  __HAL_RCC_I2C1_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

static inline void I2C_Software_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

static inline void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  OUTPUT_PIN_Init(GPIOB, GPIO_PIN_1);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
}

void I2C_Test(SSD1306 *device) {
  uint8_t init_buf[] = {
      0x00,
      0xAE,  // 关闭显示
      0xD5,  // 设置显示时钟分频比/振荡器频率
      0x80,
      0xA8,  // 设置多路复用率
      0x3F,
      0xD3,  // 设置显示偏移
      0x00,
      0x40,  // 设置显示开始行
      0xA1,  // 设置左右方向，0xA1正常 0xA0左右反置
      0xC8,  // 设置上下方向，0xC8正常 0xC0上下反置
      0xDA,  // 设置COM引脚硬件配置
      0x12,
      0x81,  // 设置对比度控制
      0xCF,
      0xD9,  // 设置预充电周期
      0xF1,
      0xDB,  // 设置VCOMH取消选择级别
      0x30,
      0xA4,  // 设置整个显示打开/关闭
      0xA6,  // 设置正常/倒转显示
      0x8D,  // 设置充电泵
      0x14,
      0xAF,  // 开启显示
  };
  I2C_Hardware_Handle *handle = (I2C_Hardware_Handle *)device->i2c->handle;
  HAL_I2C_Master_Transmit(handle->hi2c, device->i2c->address, init_buf, sizeof(init_buf), HAL_MAX_DELAY);
  uint8_t buffer[] = {0x00, 0x20, 0x00, 0x21, 0, 127, 0x22, 0, 1};
  HAL_I2C_Master_Transmit(handle->hi2c, device->i2c->address, buffer, sizeof(buffer), HAL_MAX_DELAY);
  uint8_t data[129];
  data[0] = 0x40;  // 0x40 表示后续为数据流
  for (int i = 1; i < 129; i++) data[i] = 0xFF;
  uint8_t clear[129] = {0x00};
  clear[0] = 0x40;
  int i = 0;
  // for (int j = 0; j < 10; ++j)
  while (1) {
    uint8_t buffer[] = {0x00, 0x20, 0x00, 0x21, 0, 127, 0x22, i, i + 1};
    HAL_I2C_Master_Transmit(handle->hi2c, device->i2c->address, buffer, sizeof(buffer), HAL_MAX_DELAY);
    HAL_I2C_Master_Transmit(handle->hi2c, device->i2c->address, data, 129, HAL_MAX_DELAY);
    HAL_Delay(200);
    HAL_I2C_Master_Transmit(handle->hi2c, device->i2c->address, buffer, sizeof(buffer), HAL_MAX_DELAY);
    HAL_I2C_Master_Transmit(handle->hi2c, device->i2c->address, clear, 129, HAL_MAX_DELAY);
    i = i > 6 ? 0 : i + 1;
  }
}

#define HARDWARE_FLAG

int main(void) {
  MyInit();
  MX_GPIO_Init();

  I2C_Device device;

#ifdef HARDWARE_FLAG
  I2C_Hardware_GPIO_Init();
  I2C_HandleTypeDef hi2c = {0};
  hi2c.Instance = I2C1;
  hi2c.Init.ClockSpeed = 400000;  // 通信频率：100kHz (标准模式)
  hi2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c.Init.OwnAddress1 = 0;
  hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

  I2C_Hardware_Handle handle = {.hi2c = &hi2c,
                                .SCL_Port = GPIOB,
                                .SCL_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6,
                                .SDA_Port = GPIOB,
                                .SDA_Pin = hi2c.Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7,
                                .timeout = 142};

  device = I2C_Hardware_Init(&handle);
  if (HAL_I2C_Init(&hi2c) != HAL_OK) {
    Error_Handler();
  }
#else
  I2C_Software_GPIO_Init();
  I2C_Software_Handle handle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
  };
  device = I2C_Software_Init(&handle);
#endif
  SSD1306 oled = SSD1306_Init(&device);
  I2C_Test(&oled);
  oled.PrintFormat(&oled, "%s%c%dC8T6\nFlag=", "STM32", 'F', 103);
  uint32_t count = 0;
  while (1) {
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1);
    oled.PrintFormat(&oled, "%X", count++);
    HAL_Delay(500);
    oled.Backspace(&oled, oled.Column - 5);
    oled.Column = 5;
  }
}
