#include "main.h"

#include "SPI.h"

// MAX7219 寄存器地址定义
#define REG_DECODE_MODE 0x09   // 译码模式
#define REG_INTENSITY 0x0A     // 亮度
#define REG_SCAN_LIMIT 0x0B    // 扫描限制（显示几行）
#define REG_SHUTDOWN 0x0C      // 停机模式（0:关, 1:开）
#define REG_DISPLAY_TEST 0x0F  // 显示测试

// --- 基础发送函数 ---
void MAX7219_Write(SPI_Device *device, uint8_t addr, uint8_t data) {
  uint8_t buf[2] = {addr, data};
  device->Start(device);
  device->Transmit(device, buf, 2);
  device->Stop(device);
}
int main(void) {
  MyInit();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  SPI_Device device = {
      .DOUT = (PinType){NULL, 0},
      .DIN = (PinType){GPIOA, GPIO_PIN_7},
      .CS = (PinType){GPIOA, GPIO_PIN_4},
      .CLK = (PinType){GPIOA, GPIO_PIN_5},
  };
  SPI_Device_Setup(&device);
  // SPI_HandleTypeDef hspi = {0};
  // /* SPI1 参数配置 */
  // hspi.Instance = SPI1;
  // hspi.Init.Mode = SPI_MODE_MASTER;                        // 主机模式
  // hspi.Init.Direction = SPI_DIRECTION_2LINES;              // 全双工（虽然只用发送）
  // hspi.Init.DataSize = SPI_DATASIZE_8BIT;                  // 8位数据帧
  // hspi.Init.CLKPolarity = SPI_POLARITY_LOW;                // CPOL = 0 (空闲时时钟为低)
  // hspi.Init.CLKPhase = SPI_PHASE_1EDGE;                    // CPHA = 0 (第一个边沿采样)
  // hspi.Init.NSS = SPI_NSS_SOFT;                            // 软件控制 CS 引脚
  // hspi.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;  // 72MHz / 16 = 4.5MHz
  // hspi.Init.FirstBit = SPI_FIRSTBIT_MSB;                   // 高位在前（MAX7219 必须）
  // hspi.Init.TIMode = SPI_TIMODE_DISABLE;
  // hspi.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  // hspi.Init.CRCPolynomial = 10;
  // ASSERT(HAL_SPI_Init(&hspi) == HAL_OK);
  // SPI_Device_Init(&device, &hspi);
  SPI_Device_Init(&device, NULL);
  MAX7219_Write(&device, REG_SHUTDOWN, 0x01);      // 开启工作模式
  MAX7219_Write(&device, REG_DECODE_MODE, 0x00);   // 不使用译码（直接控制像素点）
  MAX7219_Write(&device, REG_SCAN_LIMIT, 0x07);    // 扫描所有 8 行
  MAX7219_Write(&device, REG_INTENSITY, 0x05);     // 亮度设为中等 (0x00-0x0F)
  MAX7219_Write(&device, REG_DISPLAY_TEST, 0x00);  // 关闭测试模式
  // 清屏
  for (uint8_t i = 1; i <= 8; i++) {
    MAX7219_Write(&device, i, 0x00);
  }
  // --- 画一个简单的图案（比如心形） ---
  uint8_t heart[] = {0x00, 0x66, 0x99, 0x81, 0x42, 0x24, 0x18, 0x00};
  for (uint8_t i = 0; i < 8; i++) {
    MAX7219_Write(&device, i + 1, heart[i]);
  }
  // 2. 进入呼吸循环
  while (1) {
    // --- 逐渐变亮 ---
    for (uint8_t bright = 0x00; bright <= 0x0F; bright++) {
      MAX7219_Write(&device, REG_INTENSITY, bright);
      HAL_Delay(50);
    }
    // --- 逐渐变暗 ---
    for (uint8_t bright = 0x0F; bright > 0x00; bright--) {
      MAX7219_Write(&device, REG_INTENSITY, bright);
      HAL_Delay(50);
    }
  }
}