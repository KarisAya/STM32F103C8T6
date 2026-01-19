#include "I2C.h"

#define I2C_SOFTWARE
#define I2C_HARDWARE

#ifdef I2C_SOFTWARE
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

static inline void I2C_Software_Device_Stop(I2C_Device *self) {
  I2C_Software_Handle *handle = (I2C_Software_Handle *)self->handle;
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_RESET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SCL_Port, handle->SCL_Pin, GPIO_PIN_SET);
  handle->I2C_Delay(handle->delay);
  HAL_GPIO_WritePin(handle->SDA_Port, handle->SDA_Pin, GPIO_PIN_SET);
  handle->I2C_Delay(handle->delay);
}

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

void I2C_Software_Device_Write(I2C_Device *self, uint8_t *bytes, uint8_t size) {
  I2C_Software_Device_Start(self);
  I2C_Software_Device_SendByte(self, self->address);
  for (uint8_t i = 0; i < size; i++) {
    if (I2C_Software_Device_SendByte(self, bytes[i])) {
      break;
    }
  }
  I2C_Software_Device_Stop(self);
}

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

void I2C_Software_Device_Read(I2C_Device *self, uint8_t *bytes, uint8_t size) {
  I2C_Software_Device_Start(self);
  I2C_Software_Device_SendByte(self, self->address | 0x01);
  --size;
  for (uint8_t i = 0; i < size; i++) {
    bytes[i] = I2C_Software_Device_ReceiveByte(self, GPIO_PIN_RESET);
  }
  bytes[size] = I2C_Software_Device_ReceiveByte(self, GPIO_PIN_SET);
  I2C_Software_Device_Stop(self);
}

void I2C_Software_Device_Delay(uint32_t delay) {
}
void I2C_Software_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin,
      .Mode = GPIO_MODE_OUTPUT_OD,
      .Pull = GPIO_NOPULL,
      .Speed = GPIO_SPEED_FREQ_HIGH,
  };
  HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
  HAL_GPIO_WritePin(GPIOx, Pin, GPIO_PIN_SET);
}

I2C_Device I2C_Software_Init(I2C_Software_Handle *handle) {
  if (handle->SCL_Port == handle->SDA_Port) {
    I2C_Software_PIN_Init(handle->SCL_Port, handle->SCL_Pin | handle->SDA_Pin);
  } else {
    I2C_Software_PIN_Init(handle->SCL_Port, handle->SCL_Pin);
    I2C_Software_PIN_Init(handle->SDA_Port, handle->SDA_Pin);
  }
  if (handle->I2C_Delay == NULL) {
    handle->I2C_Delay = I2C_Software_Device_Delay;
  }
  I2C_Device self = {
      .handle = handle,
      .Write = I2C_Software_Device_Write,
      .Read = I2C_Software_Device_Read,
  };
  return self;
}

#endif

#ifdef I2C_HARDWARE
void I2C_Hardware_Device_Write(I2C_Device *self, uint8_t *bytes, uint8_t size) {
  I2C_Hardware_Handle *handle = (I2C_Hardware_Handle *)self->handle;
  HAL_I2C_Master_Transmit(&handle->hi2c, (uint16_t)(self->address), bytes, size, handle->timeout);
}
void I2C_Hardware_Device_Read(I2C_Device *self, uint8_t *bytes, uint8_t size) {
  I2C_Hardware_Handle *handle = (I2C_Hardware_Handle *)self->handle;
  HAL_I2C_Master_Receive(&handle->hi2c, (uint16_t)(self->address), bytes, size, handle->timeout);
}

void I2C_Hardware_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin,
      .Mode = GPIO_MODE_AF_OD,
      .Pull = GPIO_NOPULL,
      .Speed = GPIO_SPEED_FREQ_HIGH,
  };
  HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
}

I2C_Device I2C_Hardware_Init(I2C_Hardware_Handle *handle) {
  if (handle->SCL_Port == handle->SDA_Port) {
    I2C_Hardware_PIN_Init(handle->SCL_Port, handle->SCL_Pin | handle->SDA_Pin);
  } else {
    I2C_Hardware_PIN_Init(handle->SCL_Port, handle->SCL_Pin);
    I2C_Hardware_PIN_Init(handle->SDA_Port, handle->SDA_Pin);
  }
  I2C_Device self = {
      .handle = handle,
      .Write = I2C_Hardware_Device_Write,
      .Read = I2C_Hardware_Device_Read,
  };
  return self;
}

#endif