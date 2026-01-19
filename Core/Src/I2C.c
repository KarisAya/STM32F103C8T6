/**
 ******************************************************************************
 * @file    I2C.c
 * @brief   I2C 设备封装
 ******************************************************************************
 * @attention
 *
 * MIT License
 * Copyright (c) 2026 KarisAya
 *
 ******************************************************************************
 */

#include "I2C.h"

#include "main.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_i2c.h"

/****************************** I2C Software 实现 ******************************/

/// I2C Software 启动信号
static inline void I2C_Software_Device_Start(I2C_Device *self) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay(handle->delay);
}

/// I2C Software 停止信号
static inline void I2C_Software_Device_Stop(I2C_Device *self) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  handle->I2C_Delay(handle->delay);
}

/**
 * @brief I2C Software 发送一个字节
 *
 * @param byte 发送的字节
 * @return ATK信号 0 成功 1 失败
 */
static uint8_t I2C_Software_Device_SendByte(I2C_Device *self, uint8_t byte) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  for (uint8_t mask = 0x80; mask != 0x00; mask >>= 1) {
    HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, !!(byte & mask));
    handle->I2C_Delay(handle->delay);
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
    handle->I2C_Delay(handle->delay);
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
    handle->I2C_Delay(handle->delay);
  }
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->I2C_Delay(handle->delay);
  uint8_t ack = (uint8_t)HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay(handle->delay);
  return ack;
}

/**
 * @brief I2C Software 7位设备写入方法
 *
 * @param bytes 发送的字节数组指针
 * @param size 发送的字节数
 */
void I2C_Software_7BIT_Device_Write(I2C_Device *self, uint8_t *bytes, int size) {
  I2C_Software_Device_Start(self);
  if (!I2C_Software_Device_SendByte(self, (uint8_t)self->address)) {
    for (uint8_t i = 0; i < size; i++) {
      if (I2C_Software_Device_SendByte(self, bytes[i])) {
        break;
      }
    }
  }
  I2C_Software_Device_Stop(self);
}

/**
 * @brief I2C Software 10位设备写入方法
 *
 * @param bytes 发送的字节数组指针
 * @param size 发送的字节数
 */
void I2C_Software_10BIT_Device_Write(I2C_Device *self, uint8_t *bytes, int size) {
  I2C_Software_Device_Start(self);
  if (!(I2C_Software_Device_SendByte(self, (uint8_t)((self->address >> 7) & 0b00000110) + 0b11110000) ||
        I2C_Software_Device_SendByte(self, (uint8_t)(self->address & 0b11111111)))) {
    for (uint8_t i = 0; i < size; i++) {
      if (I2C_Software_Device_SendByte(self, bytes[i])) {
        break;
      }
    }
  }
  I2C_Software_Device_Stop(self);
}

/**
 * @brief I2C Software 接收一个字节
 *
 * @param ack 发送 ATK 确认信号 0:ACK 1:NACK
 * @return 接收的字节
 */
static uint8_t I2C_Software_Device_ReceiveByte(I2C_Device *self, uint8_t ack) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  uint8_t byte = 0;
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  for (uint8_t i = 0; i < 8; ++i) {
    byte <<= 1;
    handle->I2C_Delay(handle->delay);
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
    handle->I2C_Delay(handle->delay);
    if (HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin)) byte |= 0x01;
    handle->I2C_Delay(handle->delay);
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  }
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, ack);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  return byte;
}

/**
 * @brief I2C Software 7位设备读取方法
 *
 * @param bytes 接收的字节数组指针
 * @param size 接收的字节数
 */
void I2C_Software_7BIT_Device_Read(I2C_Device *self, uint8_t *bytes, int size) {
  I2C_Software_Device_Start(self);
  if (!I2C_Software_Device_SendByte(self, self->address | 0x01)) {
    --size;
    for (uint8_t i = 0; i < size; i++) {
      bytes[i] = I2C_Software_Device_ReceiveByte(self, GPIO_PIN_RESET);
    }
    bytes[size] = I2C_Software_Device_ReceiveByte(self, GPIO_PIN_SET);
  }
  I2C_Software_Device_Stop(self);
}

/**
 * @brief I2C Software 10位设备读取方法
 *
 * @param bytes 接收的字节数组指针
 * @param size 接收的字节数
 */
void I2C_Software_10BIT_Device_Read(I2C_Device *self, uint8_t *bytes, int size) {
  I2C_Software_Device_Start(self);
  uint8_t addr = (uint8_t)((self->address >> 7) & 0b00000110) | 0b11110000;
  if (!(I2C_Software_Device_SendByte(self, addr) ||
        I2C_Software_Device_SendByte(self, (uint8_t)(self->address & 0b11111111)))) {
    I2C_Software_Device_Start(self);
    if (!I2C_Software_Device_SendByte(self, addr | 0x01)) {
      --size;
      for (uint8_t i = 0; i < size; i++) {
        bytes[i] = I2C_Software_Device_ReceiveByte(self, GPIO_PIN_RESET);
      }
      bytes[size] = I2C_Software_Device_ReceiveByte(self, GPIO_PIN_SET);
    }
  }
  I2C_Software_Device_Stop(self);
}

/**
 * @brief I2C Software 7位设备先写后读方法
 *
 * @param send_data 发送的字节数组指针
 * @param send_size 发送的字节数，范围 1-2
 * @param bytes 接收字节数组指针
 * @param size 接收的字节数
 */
void I2C_Software_7BIT_MemRead(I2C_Device *self, uint8_t *send_data, int send_size, uint8_t *bytes, int size) {
  I2C_Software_Device_Start(self);
  if (I2C_Software_Device_SendByte(self, self->address)) {
    I2C_Software_Device_Stop(self);
    return;
  }
  for (uint8_t i = 0; i < send_size; ++i) {
    if (I2C_Software_Device_SendByte(self, send_data[i])) {
      I2C_Software_Device_Stop(self);
      return;
    }
  }
  I2C_Software_7BIT_Device_Read(self, bytes, size);
}

/**
 * @brief I2C Software 10位设备先写后读方法
 *
 * @param send_data 发送的字节数组指针
 * @param send_size 发送的字节数，范围 1-2
 * @param bytes 接收字节数组指针
 * @param size 接收的字节数
 */
void I2C_Software_10BIT_MemRead(I2C_Device *self, uint8_t *send_data, int send_size, uint8_t *bytes, int size) {
  I2C_Software_Device_Start(self);
  uint8_t addr = (uint8_t)((self->address >> 7) & 0b00000110) + 0b11110000;
  if (I2C_Software_Device_SendByte(self, addr) ||
      I2C_Software_Device_SendByte(self, (uint8_t)(self->address & 0b11111111))) {
    I2C_Software_Device_Stop(self);
    return;
  }
  for (uint8_t i = 0; i < send_size; ++i) {
    if (I2C_Software_Device_SendByte(self, send_data[i])) {
      I2C_Software_Device_Stop(self);
      return;
    }
  }
  I2C_Software_Device_Start(self);  // Restart
  if (!I2C_Software_Device_SendByte(self, addr | 0x01)) {
    --size;
    for (uint8_t i = 0; i < size; i++) {
      bytes[i] = I2C_Software_Device_ReceiveByte(self, GPIO_PIN_RESET);
    }
    bytes[size] = I2C_Software_Device_ReceiveByte(self, GPIO_PIN_SET);
  }
  I2C_Software_Device_Stop(self);
}

void I2C_Software_Device_Delay(uint32_t delay) {
}

/**
 * @brief 初始化 I2C Software 设备
 *
 * @param bytes 接收的字节数组指针
 * @param size 接收的字节数
 *
 * @return I2C_Device 结构体
 *
 * @note 引脚设置为开漏输出
 */

I2C_Device I2C_Software_Init(I2C_Software_Handle *handle) {
  if (handle->SCL_Port == handle->SDA_Port) {
    OUTPUT_OD_PIN_Init(handle->SCL_Port, handle->SCL_Pin | handle->SDA_Pin, GPIO_NOPULL);
  } else {
    OUTPUT_OD_PIN_Init(handle->SCL_Port, handle->SCL_Pin, GPIO_NOPULL);
    OUTPUT_OD_PIN_Init(handle->SDA_Port, handle->SDA_Pin, GPIO_NOPULL);
  }
  if (handle->I2C_Delay == NULL) {
    handle->I2C_Delay = I2C_Software_Device_Delay;
  }
  handle->ADDR_MODE = handle->ADDR_MODE == 10 ? 10 : 7;
  I2C_Device self = {.handle = handle};
  if (handle->ADDR_MODE == 10) {
    self.Write = I2C_Software_10BIT_Device_Write;
    self.Read = I2C_Software_10BIT_Device_Read;
    self.MemRead = I2C_Software_10BIT_MemRead;
  } else {
    self.Write = I2C_Software_7BIT_Device_Write;
    self.Read = I2C_Software_7BIT_Device_Read;
    self.MemRead = I2C_Software_7BIT_MemRead;
  }

  return self;
}

/****************************** I2C Hardware 实现 ******************************/

/**
 * @brief I2C Hardware 设备写入方法
 *
 * @param bytes 发送的字节数组指针
 * @param size 发送的字节数
 */
void I2C_Hardware_Device_Write(I2C_Device *self, uint8_t *bytes, int size) {
  I2C_Hardware_Handle *handle = (I2C_Hardware_Handle *)self->handle;
  HAL_I2C_Master_Transmit(handle->hi2c, self->address, bytes, size, handle->timeout);
}

/**
 * @brief I2C Hardware 设备读取方法
 *
 * @param bytes 接收字节数组指针
 * @param size 接收的字节数
 */
void I2C_Hardware_Device_Read(I2C_Device *self, uint8_t *bytes, int size) {
  I2C_Hardware_Handle *handle = (I2C_Hardware_Handle *)self->handle;
  HAL_I2C_Master_Receive(handle->hi2c, self->address, bytes, size, handle->timeout);
}

/**
 * @brief I2C Hardware 设备先写后读方法
 *
 * @param send_data 发送的字节数组指针
 * @param send_size 发送的字节数，范围 1-2
 * @param bytes 接收字节数组指针
 * @param size 接收的字节数
 */
void I2C_Hardware_MemRead(I2C_Device *self, uint8_t *send_data, int send_size, uint8_t *bytes, int size) {
  I2C_Hardware_Handle *handle = (I2C_Hardware_Handle *)self->handle;
  if (send_size == 1) {
    HAL_I2C_Mem_Read(handle->hi2c, self->address, *send_data, I2C_MEMADD_SIZE_8BIT, bytes, size, handle->timeout);
  } else if (send_size == 2) {
    HAL_I2C_Mem_Read(handle->hi2c,
                     self->address,
                     ((uint16_t)send_data[0]) << 8 | send_data[1],
                     I2C_MEMADD_SIZE_16BIT,
                     bytes,
                     size,
                     handle->timeout);
  }
}

I2C_Device I2C_Hardware_Init(I2C_Hardware_Handle *handle) {
  if (handle->SCL_Port == handle->SDA_Port) {
    AF_OD_PIN_Init(handle->SCL_Port, handle->SCL_Pin | handle->SDA_Pin, GPIO_NOPULL);
  } else {
    AF_OD_PIN_Init(handle->SCL_Port, handle->SCL_Pin, GPIO_NOPULL);
    AF_OD_PIN_Init(handle->SDA_Port, handle->SDA_Pin, GPIO_NOPULL);
  }
  I2C_Device self = {
      .handle = handle,
      .Write = I2C_Hardware_Device_Write,
      .Read = I2C_Hardware_Device_Read,
      .MemRead = I2C_Hardware_MemRead,
  };
  return self;
}