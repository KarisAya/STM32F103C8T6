#include "IIC.h"

#include <stdint.h>

#define IIC_SOFTWARE
#define IIC_HARDWARE

#ifdef IIC_SOFTWARE
static inline void IIC_Software_Device_Start(IIC_Device *self) {
  IIC_Software_Handle *handle = (IIC_Software_Handle *)self->handle;
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_RESET);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->IIC_Delay(handle->delay);
}

static inline void IIC_Software_Device_Stop(IIC_Device *self) {
  IIC_Software_Handle *handle = (IIC_Software_Handle *)self->handle;
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_RESET);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  handle->IIC_Delay(handle->delay);
}

static uint8_t IIC_Software_Device_SendByte(IIC_Device *self, uint8_t byte) {
  IIC_Software_Handle *handle = (IIC_Software_Handle *)self->handle;
  for (uint8_t mask = 0x80; mask != 0x00; mask >>= 1) {
    HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, !!(byte & mask));
    handle->IIC_Delay(handle->delay);
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
    handle->IIC_Delay(handle->delay);
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
    handle->IIC_Delay(handle->delay);
  }
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->IIC_Delay(handle->delay);
  uint8_t ack = (uint8_t)HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->IIC_Delay(handle->delay);
  return ack;
}

void IIC_Software_Device_Write(IIC_Device *self, uint8_t *bytes, uint8_t size) {
  IIC_Software_Device_Start(self);
  IIC_Software_Device_SendByte(self, self->address);
  for (uint8_t i = 0; i < size; i++) {
    if (IIC_Software_Device_SendByte(self, bytes[i])) {
      break;
    }
  }
  IIC_Software_Device_Stop(self);
}

static uint8_t IIC_Software_Device_ReceiveByte(IIC_Device *self, uint8_t ack) {
  IIC_Software_Handle *handle = (IIC_Software_Handle *)self->handle;
  uint8_t byte = 0;
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  for (uint8_t i = 0; i < 8; ++i) {
    byte <<= 1;
    handle->IIC_Delay(handle->delay);
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
    handle->IIC_Delay(handle->delay);
    if (HAL_GPIO_ReadPin(handle->SDA_Port, handle->SDA_Pin)) byte |= 0x01;
    handle->IIC_Delay(handle->delay);
    HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  }
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, ack);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_RESET);
  handle->IIC_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  return byte;
}

void IIC_Software_Device_Read(IIC_Device *self, uint8_t *bytes, uint8_t size) {
  IIC_Software_Device_Start(self);
  IIC_Software_Device_SendByte(self, self->address | 0x01);
  --size;
  for (uint8_t i = 0; i < size; i++) {
    bytes[i] = IIC_Software_Device_ReceiveByte(self, GPIO_PIN_RESET);
  }
  bytes[size] = IIC_Software_Device_ReceiveByte(self, GPIO_PIN_SET);
  IIC_Software_Device_Stop(self);
}

void IIC_Software_Device_Delay(uint32_t delay) {
}
void IIC_Software_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin,
      .Mode = GPIO_MODE_OUTPUT_OD,
      .Pull = GPIO_NOPULL,
      .Speed = GPIO_SPEED_FREQ_HIGH,
  };
  HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
  HAL_GPIO_WritePin(GPIOx, Pin, GPIO_PIN_SET);
}

IIC_Device IIC_Software_Init(IIC_Software_Handle *handle) {
  if (handle->SCL_Port == handle->SDA_Port) {
    IIC_Software_PIN_Init(handle->SCL_Port, handle->SCL_Pin | handle->SDA_Pin);
  } else {
    IIC_Software_PIN_Init(handle->SCL_Port, handle->SCL_Pin);
    IIC_Software_PIN_Init(handle->SDA_Port, handle->SDA_Pin);
  }
  if (handle->IIC_Delay == NULL) {
    handle->IIC_Delay = IIC_Software_Device_Delay;
  }
  IIC_Device self = {
      .handle = handle,
      .Write = IIC_Software_Device_Write,
      .Read = IIC_Software_Device_Read,
  };
  return self;
}

#endif

#ifdef IIC_HARDWARE
void IIC_Hardware_Device_Write(IIC_Device *self, uint8_t *bytes, uint8_t size) {
  IIC_Hardware_Handle *handle = (IIC_Hardware_Handle *)self->handle;
  HAL_I2C_Master_Transmit(&handle->hi2c, (uint16_t)(self->address), bytes, size, handle->timeout);
}
void IIC_Hardware_Device_Read(IIC_Device *self, uint8_t *bytes, uint8_t size) {
  IIC_Hardware_Handle *handle = (IIC_Hardware_Handle *)self->handle;
  HAL_I2C_Master_Receive(&handle->hi2c, (uint16_t)(self->address), bytes, size, handle->timeout);
}

void IIC_Hardware_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin,
      .Mode = GPIO_MODE_AF_OD,
      .Pull = GPIO_NOPULL,
      .Speed = GPIO_SPEED_FREQ_HIGH,
  };
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

IIC_Device IIC_Hardware_Init(IIC_Hardware_Handle *handle) {
  if (handle->SCL_Port == handle->SDA_Port) {
    IIC_Hardware_PIN_Init(handle->SCL_Port, handle->SCL_Pin | handle->SDA_Pin);
  } else {
    IIC_Hardware_PIN_Init(handle->SCL_Port, handle->SCL_Pin);
    IIC_Hardware_PIN_Init(handle->SDA_Port, handle->SDA_Pin);
  }
  IIC_Device self = {
      .handle = handle,
      .Write = IIC_Hardware_Device_Write,
      .Read = IIC_Hardware_Device_Read,
  };
  return self;
}

#endif