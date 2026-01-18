#include "IIC.h"

static inline uint8_t IIC_Device_Start(IIC_Device *self) {
  HAL_GPIO_WritePin(self->SDA_Port, self->SDA_Pin, GPIO_PIN_SET);
  self->IIC_Delay(self->delay);
  HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_SET);
  self->IIC_Delay(self->delay);
  HAL_GPIO_WritePin(self->SDA_Port, self->SDA_Pin, GPIO_PIN_RESET);
  self->IIC_Delay(self->delay);
  HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_RESET);
  self->IIC_Delay(self->delay);
  return 1;
}

static inline uint8_t IIC_Device_Stop(IIC_Device *self) {
  HAL_GPIO_WritePin(self->SDA_Port, self->SDA_Pin, GPIO_PIN_RESET);
  self->IIC_Delay(self->delay);
  HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_SET);
  self->IIC_Delay(self->delay);
  HAL_GPIO_WritePin(self->SDA_Port, self->SDA_Pin, GPIO_PIN_SET);
  self->IIC_Delay(self->delay);
  return 0;
}

static uint8_t IIC_Device_SendByte(IIC_Device *self, uint8_t byte) {
  for (uint8_t mask = 0x80; mask != 0x00; mask >>= 1) {
    HAL_GPIO_WritePin(self->SDA_Port, self->SDA_Pin, !!(byte & mask));
    self->IIC_Delay(self->delay);
    HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_SET);
    self->IIC_Delay(self->delay);
    HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_RESET);
    self->IIC_Delay(self->delay);
  }
  HAL_GPIO_WritePin(self->SDA_Port, self->SDA_Pin, GPIO_PIN_SET);
  self->IIC_Delay(self->delay);
  HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_SET);
  self->IIC_Delay(self->delay);
  uint8_t ack = (uint8_t)HAL_GPIO_ReadPin(self->SDA_Port, self->SDA_Pin);
  HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_RESET);
  self->IIC_Delay(self->delay);
  return ack;
}

static void IIC_Device_Write(IIC_Device *self, uint8_t *bytes, uint8_t size) {
  IIC_Session(self) {
    for (uint8_t i = 0; i < size; i++) {
      if (self->SendByte(self, bytes[i])) {
        break;
      }
    }
  }
}

static void IIC_Device_SendByteOnly(IIC_Device *self, uint8_t byte) {
  for (uint8_t mask = 0x80; mask != 0x00; mask >>= 1) {
    HAL_GPIO_WritePin(self->SDA_Port, self->SDA_Pin, !!(byte & mask));
    self->IIC_Delay(self->delay);
    HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_SET);
    self->IIC_Delay(self->delay);
    HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_RESET);
    self->IIC_Delay(self->delay);
  }
  HAL_GPIO_WritePin(self->SDA_Port, self->SDA_Pin, GPIO_PIN_SET);
  self->IIC_Delay(self->delay);
  HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_SET);
  self->IIC_Delay(self->delay);
  HAL_GPIO_WritePin(self->SCL_Port, self->SCL_Pin, GPIO_PIN_RESET);
  self->IIC_Delay(self->delay);
}

static void IIC_Device_WriteOnly(IIC_Device *self, uint8_t *bytes, uint8_t size) {
  IIC_Session(self) {
    for (uint8_t i = 0; i < size; i++) {
      self->SendByteOnly(self, bytes[i]);
    }
  }
}

static void IIC_Device_Delay(int16_t loop) {
}

void IIC_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin) {
  GPIO_InitTypeDef GPIO_InitStruct = {
      .Pin = Pin,
      .Mode = GPIO_MODE_OUTPUT_OD,
      .Pull = GPIO_NOPULL,
      .Speed = GPIO_SPEED_FREQ_HIGH,
  };
  HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
  HAL_GPIO_WritePin(GPIOx, Pin, GPIO_PIN_SET);
}

IIC_Device IIC_Device_Init(GPIO_TypeDef *SCL_Port, uint16_t SCL_Pin, GPIO_TypeDef *SDA_Port, uint16_t SDA_Pin) {
  if (SCL_Port == SDA_Port) {
    IIC_PIN_Init(SCL_Port, SCL_Pin | SDA_Pin);
  } else {
    IIC_PIN_Init(SCL_Port, SCL_Pin);
    IIC_PIN_Init(SDA_Port, SDA_Pin);
  }
  IIC_Device self = {.SCL_Port = SCL_Port,
                     .SCL_Pin = SCL_Pin,
                     .SDA_Port = SDA_Port,
                     .SDA_Pin = SDA_Pin,
                     .delay = 0,
                     .Start = IIC_Device_Start,
                     .Stop = IIC_Device_Stop,
                     .SendByte = IIC_Device_SendByte,
                     .Write = IIC_Device_Write,
                     .SendByteOnly = IIC_Device_SendByteOnly,
                     .WriteOnly = IIC_Device_WriteOnly,
                     .IIC_Delay = IIC_Device_Delay};
  return self;
}
