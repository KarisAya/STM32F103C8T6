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

#include <stdint.h>

#include "main.h"
#include "stm32f1xx_hal_gpio.h"

#define ACK GPIO_PIN_RESET
#define NACK GPIO_PIN_SET

/****************************** I2C Software 实现 ******************************
 *
 * @attention
 * I2C Software 模拟的时钟周期所有方法都会假设上一周期已结束。
 * I2C Software 只支持针脚在开漏输出模式。WritePin 只能保证拉低不保证拉高。
 * 拉高需使用 I2C_Software_SCL_PullUP/I2C_Software_SDA_PullUP
 * I2C Software 不支持多主机
 *
 *******************************************************************************/

/// I2C Software 拉高 SCL
static inline void I2C_Software_SCL_PullUP(I2C_Software_Handle *handle) {
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->I2C_Delay();
  if (HAL_GPIO_ReadPin(handle->SCL_Port, handle->SCL_Pin) == GPIO_PIN_SET) return;
  uint32_t timeout_tick = HAL_GetTick() + handle->timeout;
  while (HAL_GPIO_ReadPin(handle->SCL_Port, handle->SCL_Pin) != GPIO_PIN_SET) ASSERT(HAL_GetTick() < timeout_tick);
}

/// I2C Software 拉高 SDA
static inline void I2C_Software_SDA_PullUP(I2C_Software_Handle *handle) {
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  handle->I2C_Delay();
  if (HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin) == GPIO_PIN_SET) return;
  uint32_t timeout_tick = HAL_GetTick() + handle->timeout;
  while (HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin) != GPIO_PIN_SET) ASSERT(HAL_GetTick() < timeout_tick);
}

/// I2C Software Start 信号
static inline void I2C_Software_Device_Start(I2C_Device *self) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  // Start 信号一定在总线空闲时发送，Stop 总会保证总线空闲。这里不再进行空闲检查。
  // uint32_t timeout_tick = HAL_GetTick() + handle->timeout;
  // while (HAL_GPIO_ReadPin(handle->SCL_Port, handle->SCL_Pin) != GPIO_PIN_SET) ASSERT(HAL_GetTick() < timeout_tick);
  // while (HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin) != GPIO_PIN_SET) ASSERT(HAL_GetTick() < timeout_tick);
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay();
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay();
}
static inline void I2C_Software_Device_ReStart(I2C_Device *self) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  if (HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin) == GPIO_PIN_RESET) {
    I2C_Software_SDA_PullUP(handle);
  }
  I2C_Software_SCL_PullUP(handle);
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay();
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay();
}

/// I2C Software 停止信号
static inline void I2C_Software_Device_Stop(I2C_Device *self) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  // I2C 任何帧结束时都保证 SCL 为低，这里不再进行 SCL 检查。
  // uint32_t timeout_tick = HAL_GetTick() + handle->timeout;
  // while (HAL_GPIO_ReadPin(handle->SCL_Port, handle->SCL_Pin) != GPIO_PIN_RESET) ASSERT(HAL_GetTick() <
  // timeout_tick);
  if (HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin) == GPIO_PIN_SET) {
    HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_RESET);
    handle->I2C_Delay();
  }
  I2C_Software_SCL_PullUP(handle);
  I2C_Software_SDA_PullUP(handle);
}

/**
 * @brief I2C Software 发送一个字节
 *
 * @param byte 发送的字节
 * @return ACK 信号 0 成功 1 失败
 */
static inline uint8_t I2C_Software_Device_TransmitByte(I2C_Device *self, uint8_t byte) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  for (uint8_t mask = 0x80; mask != 0x00; mask >>= 1) {
    if (byte & mask) {
      I2C_Software_SDA_PullUP(handle);
    } else {
      HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_RESET);
      handle->I2C_Delay();
    }
    I2C_Software_SCL_PullUP(handle);
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
    handle->I2C_Delay();
  }
  I2C_Software_SDA_PullUP(handle);
  I2C_Software_SCL_PullUP(handle);
  GPIO_PinState ack = HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay();
  // return ack == ACK ? 0 : 1;
  return ack;
}

/**
 * @brief I2C Software 接收一个字节
 *
 * @param ack 发送 ACK 确认信号 0:ACK 1:NACK
 * @return 接收的字节
 */
static inline uint8_t I2C_Software_Device_ReceiveByte(I2C_Device *self, GPIO_PinState ack) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  uint8_t byte = 0;
  I2C_Software_SDA_PullUP(handle);
  for (uint8_t i = 0; i < 8; ++i) {
    byte <<= 1;
    I2C_Software_SCL_PullUP(handle);
    if (HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin)) byte |= 0x01;
    handle->I2C_Delay();
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
    handle->I2C_Delay();
  }
  if (ack == ACK) {
    HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, ACK);
    handle->I2C_Delay();
  } else {
    I2C_Software_SDA_PullUP(handle);
  }
  I2C_Software_SCL_PullUP(handle);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay();
  return byte;
}

static inline uint8_t I2C_Software_Device_Transmit(I2C_Device *self, uint8_t *bytes, int size) {
  for (uint8_t i = 0; i < size; i++) {
    if (I2C_Software_Device_TransmitByte(self, bytes[i]) == NACK) return 1;
  }
  return 0;
}

static inline void I2C_Software_Device_Receive(I2C_Device *self, uint8_t *bytes, int size) {
  --size;
  for (uint8_t i = 0; i < size; i++) {
    bytes[i] = I2C_Software_Device_ReceiveByte(self, ACK);
  }
  bytes[size] = I2C_Software_Device_ReceiveByte(self, NACK);
}

/**
 * @brief I2C Software 7位设备写入方法
 *
 * @param bytes 发送的字节数组指针
 * @param size 发送的字节数
 */
void I2C_Software_7BIT_Device_Write(I2C_Device *self, uint8_t *bytes, int size) {
  I2C_Software_Device_Start(self);
  if (I2C_Software_Device_TransmitByte(self, self->address) == ACK) I2C_Software_Device_Transmit(self, bytes, size);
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
  if (!(I2C_Software_Device_TransmitByte(self, (uint8_t)((self->address >> 7) & 0b00000110) + 0b11110000) ||
        I2C_Software_Device_TransmitByte(self, (uint8_t)self->address)))
    I2C_Software_Device_Transmit(self, bytes, size);
  I2C_Software_Device_Stop(self);
}

/**
 * @brief I2C Software 7位设备二次写入方法
 *
 * @param data0 第一次发送的字节数组指针
 * @param size0 第一次发送的字节数，范围 1-2
 * @param data1 第二次发送字节数组指针
 * @param size1 第二次发送的字节数
 */
void I2C_Software_7BIT_Device_MemWrite(I2C_Device *self, uint8_t *data0, int size0, uint8_t *data1, int size1) {
  I2C_Software_Device_Start(self);
  if (I2C_Software_Device_TransmitByte(self, self->address)) goto stop;
  if (I2C_Software_Device_Transmit(self, data0, size0)) goto stop;
  I2C_Software_Device_ReStart(self);  // Restart
  if (I2C_Software_Device_TransmitByte(self, self->address)) goto stop;
  if (I2C_Software_Device_Transmit(self, data1, size1)) goto stop;
stop:
  I2C_Software_Device_Stop(self);
}

/**
 * @brief I2C Software 10位设备二次写入方法
 *
 * @param data0 第一次发送的字节数组指针
 * @param size0 第一次发送的字节数，范围 1-2
 * @param data1 第二次发送字节数组指针
 * @param size1 第二次发送的字节数
 */
void I2C_Software_10BIT_Device_MemWrite(I2C_Device *self, uint8_t *data0, int size0, uint8_t *data1, int size1) {
  I2C_Software_Device_Start(self);
  uint8_t addr = (uint8_t)((self->address >> 7) & 0b00000110) | 0b11110000;
  if (I2C_Software_Device_TransmitByte(self, addr) || I2C_Software_Device_TransmitByte(self, (uint8_t)self->address))
    goto stop;
  if (I2C_Software_Device_Transmit(self, data0, size0)) goto stop;
  I2C_Software_Device_ReStart(self);  // Restart
  if (I2C_Software_Device_TransmitByte(self, addr)) goto stop;
  if (I2C_Software_Device_Transmit(self, data1, size1)) goto stop;
stop:
  I2C_Software_Device_Stop(self);
}

/**
 * @brief I2C Software 7位设备读取方法
 *
 * @param bytes 接收的字节数组指针
 * @param size 接收的字节数
 */
void I2C_Software_7BIT_Device_Read(I2C_Device *self, uint8_t *bytes, int size) {
  I2C_Software_Device_Start(self);
  if (!I2C_Software_Device_TransmitByte(self, self->address | 0x01)) {
    I2C_Software_Device_Receive(self, bytes, size);
  };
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
  if (I2C_Software_Device_TransmitByte(self, addr) || I2C_Software_Device_TransmitByte(self, (uint8_t)self->address))
    goto stop;
  I2C_Software_Device_ReStart(self);
  if (I2C_Software_Device_TransmitByte(self, addr | 0x01)) goto stop;
  I2C_Software_Device_Receive(self, bytes, size);
stop:
  I2C_Software_Device_Stop(self);
}

/**
 * @brief I2C Software 7位设备先写后读方法
 *
 * @param w_data 发送的字节数组指针
 * @param w_size 发送的字节数，范围 1-2
 * @param r_data 接收字节数组指针
 * @param r_size 接收的字节数
 */
void I2C_Software_7BIT_Device_MemRead(I2C_Device *self, uint8_t *w_data, int w_size, uint8_t *r_data, int r_size) {
  I2C_Software_Device_Start(self);
  if (I2C_Software_Device_TransmitByte(self, self->address)) goto stop;
  if (I2C_Software_Device_Transmit(self, w_data, w_size)) goto stop;
  I2C_Software_Device_ReStart(self);
  if (I2C_Software_Device_TransmitByte(self, self->address | 0x01)) goto stop;
  I2C_Software_Device_Receive(self, r_data, r_size);
stop:
  I2C_Software_Device_Stop(self);
}

/**
 * @brief I2C Software 10位设备先写后读方法
 *
 * @param w_data 发送的字节数组指针
 * @param w_size 发送的字节数，范围 1-2
 * @param r_data 接收字节数组指针
 * @param r_size 接收的字节数
 */
void I2C_Software_10BIT_Device_MemRead(I2C_Device *self, uint8_t *w_data, int w_size, uint8_t *r_data, int r_size) {
  I2C_Software_Device_Start(self);
  uint8_t addr = (uint8_t)((self->address >> 7) & 0b00000110) | 0b11110000;
  if (I2C_Software_Device_TransmitByte(self, addr) || I2C_Software_Device_TransmitByte(self, (uint8_t)self->address))
    goto stop;
  if (I2C_Software_Device_Transmit(self, w_data, w_size)) goto stop;
  I2C_Software_Device_ReStart(self);  // Restart
  if (I2C_Software_Device_TransmitByte(self, addr)) goto stop;
  I2C_Software_Device_Receive(self, r_data, r_size);
stop:
  I2C_Software_Device_Stop(self);
}

void I2C_Software_Device_Delay(I2C_Software_Handle *self) {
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

void I2C_Software_Handle_Setup(I2C_Software_Handle *handle) {
  if (handle->SCL_Port == handle->SDA_Port) {
    OUTPUT_OD_PIN_Init(handle->SCL_Port, handle->SCL_Pin | handle->SDA_Pin, GPIO_NOPULL);
  } else {
    OUTPUT_OD_PIN_Init(handle->SCL_Port, handle->SCL_Pin, GPIO_NOPULL);
    OUTPUT_OD_PIN_Init(handle->SDA_Port, handle->SDA_Pin, GPIO_NOPULL);
  }
  if (handle->I2C_Delay == NULL) {
    handle->I2C_Delay = I2C_Software_Device_Delay;
  }
  if (handle->timeout == 0) {
    handle->timeout = 500;
  }
  handle->ADDR_MODE = handle->ADDR_MODE == 10 ? 10 : 7;
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  if (HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin) != GPIO_PIN_SET) {
    for (int i = 0; i < 9; i++) {
      HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
      handle->I2C_Delay();
      HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
      handle->I2C_Delay();
    }
  }
  I2C_Software_SDA_PullUP(handle);
  I2C_Software_SCL_PullUP(handle);
}

I2C_Device I2C_Software_Init(I2C_Software_Handle *handle) {
  I2C_Device self = {.handle = handle};
  if (handle->ADDR_MODE == 10) {
    self.Write = I2C_Software_10BIT_Device_Write;
    self.MemWrite = I2C_Software_10BIT_Device_MemWrite;
    self.Read = I2C_Software_10BIT_Device_Read;
    self.MemRead = I2C_Software_10BIT_Device_MemRead;
  } else {
    self.Write = I2C_Software_7BIT_Device_Write;
    self.MemWrite = I2C_Software_7BIT_Device_MemWrite;
    self.Read = I2C_Software_7BIT_Device_Read;
    self.MemRead = I2C_Software_7BIT_Device_MemRead;
  }
  return self;
}

/****************************** I2C Hardware 实现 ******************************
 *
 *
 *
 *
 *******************************************************************************/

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
 * @brief I2C Hardware 设备二次写入方法
 *
 * @param data0 第一次发送的字节数组指针
 * @param size0 第一次发送的字节数，范围 1-2
 * @param data1 第二次发送字节数组指针
 * @param size1 第二次发送的字节数
 */
void I2C_Hardware_Device_MemWrite(I2C_Device *self, uint8_t *data0, int size0, uint8_t *data1, int size1) {
  I2C_Hardware_Handle *handle = (I2C_Hardware_Handle *)self->handle;
  if (size0 == 1) {
    HAL_I2C_Mem_Write(handle->hi2c, self->address, *data0, I2C_MEMADD_SIZE_8BIT, data1, size1, handle->timeout);
  } else if (size0 == 2) {
    HAL_I2C_Mem_Write(handle->hi2c,
                      self->address,
                      ((uint16_t)data0[0]) << 8 | data0[1],
                      I2C_MEMADD_SIZE_16BIT,
                      data1,
                      size1,
                      handle->timeout);
  }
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
 * @param w_data 发送的字节数组指针
 * @param w_size 发送的字节数，范围 1-2
 * @param r_data 接收字节数组指针
 * @param r_size 接收的字节数
 */
void I2C_Hardware_MemRead(I2C_Device *self, uint8_t *w_data, int w_size, uint8_t *r_data, int r_size) {
  I2C_Hardware_Handle *handle = (I2C_Hardware_Handle *)self->handle;
  if (w_size == 1) {
    HAL_I2C_Mem_Read(handle->hi2c, self->address, *w_data, I2C_MEMADD_SIZE_8BIT, r_data, r_size, handle->timeout);
  } else if (w_size == 2) {
    HAL_I2C_Mem_Read(handle->hi2c,
                     self->address,
                     ((uint16_t)w_data[0]) << 8 | w_data[1],  // I2C 的字节流是大端序
                     I2C_MEMADD_SIZE_16BIT,
                     r_data,
                     r_size,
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
      .MemWrite = I2C_Hardware_Device_MemWrite,
      .Read = I2C_Hardware_Device_Read,
      .MemRead = I2C_Hardware_MemRead,

  };
  return self;
}