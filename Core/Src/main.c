#include "main.h"

#include <stdint.h>

#include "IIC.h"
#include "SSD1306.h"

static void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  OUTPUT_PIN_Init(GPIOC, GPIO_PIN_13);
}

int main(void) {
  MyInit();
  MX_GPIO_Init();
  I2C_HandleTypeDef hi2c = {0};
  hi2c.Instance = I2C2;
  hi2c.Init.ClockSpeed = 100000;  // 通信频率：100kHz (标准模式)
  hi2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c.Init.OwnAddress1 = 0;  // 作为主机时，设为0
  hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c) != HAL_OK) {
    Error_Handler();
  }
  IIC_Hardware_Handle hardware_handle = {.hi2c = hi2c};

  hardware_handle.SCL_Pin = hardware_handle.hi2c.Instance == I2C2 ? GPIO_PIN_10 : GPIO_PIN_6;
  hardware_handle.SDA_Pin = hardware_handle.hi2c.Instance == I2C2 ? GPIO_PIN_11 : GPIO_PIN_7;
  hardware_handle.SCL_Port = GPIOB;
  hardware_handle.SDA_Port = GPIOB;

  IIC_Device hardware = IIC_Hardware_Init(&hardware_handle);

  IIC_Software_Handle software_handle = {
      .SCL_Port = GPIOB,
      .SCL_Pin = GPIO_PIN_12,
      .SDA_Port = GPIOB,
      .SDA_Pin = GPIO_PIN_13,
  };

  IIC_Device software = IIC_Software_Init(&software_handle);

  // oled.PrintFormat(&oled, "%s%c%dC8T6\n", "STM32", 'F', 103);
  // uint8_t Flag = 0;
  // while (1) {
  //   // HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
  //   oled.PrintFormat(&oled, "Flag=%X", Flag++);
  //   HAL_Delay(500);
  //   oled.Backspace(&oled, oled.Column - 5);
  //   oled.Column = 0;
  // }
}
