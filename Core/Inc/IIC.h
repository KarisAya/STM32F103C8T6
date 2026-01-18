#ifndef __IIC_H
#define __IIC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

typedef struct IIC_Device {
  GPIO_TypeDef *SCL_Port;
  uint16_t SCL_Pin;
  GPIO_TypeDef *SDA_Port;
  uint16_t SDA_Pin;
  int16_t delay;
  uint8_t (*Start)(struct IIC_Device *self);
  uint8_t (*Stop)(struct IIC_Device *self);
  uint8_t (*SendByte)(struct IIC_Device *self, uint8_t byte);
  void (*Write)(struct IIC_Device *self, uint8_t *bytes, uint8_t length);
  void (*SendByteOnly)(struct IIC_Device *self, uint8_t byte);
  void (*WriteOnly)(struct IIC_Device *self, uint8_t *bytes, uint8_t length);
  void (*IIC_Delay)(int16_t loop);
} IIC_Device;

void IIC_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin);

IIC_Device IIC_Device_Init(GPIO_TypeDef *SCL_Port, uint16_t SCL_Pin, GPIO_TypeDef *SDA_Port, uint16_t SDA_Pin);

#ifndef IIC_Session

#define IIC_Session(self) for (uint8_t flag = self->Start(self); flag; flag = self->Stop(self))

#endif

#ifdef __cplusplus
}
#endif

#endif /* __IIC_H */