#ifndef __IIC_H
#define __IIC_H

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

typedef struct IIC_Device {
  void *handle;
  uint8_t address;
  void (*Write)(struct IIC_Device *self, uint8_t *bytes, uint8_t length);
  void (*Read)(struct IIC_Device *self, uint8_t *bytes, uint8_t length);
} IIC_Device;

typedef struct IIC_Software_Handle {
  GPIO_TypeDef *SCL_Port;
  uint16_t SCL_Pin;
  GPIO_TypeDef *SDA_Port;
  uint16_t SDA_Pin;
  uint32_t delay;
  void (*IIC_Delay)(uint32_t delay);
} IIC_Software_Handle;

void IIC_Software_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin);

IIC_Device IIC_Software_Init(IIC_Software_Handle *handle);

typedef struct IIC_Hardware_Handle {
  I2C_HandleTypeDef hi2c;
  GPIO_TypeDef *SCL_Port;
  uint16_t SCL_Pin;
  GPIO_TypeDef *SDA_Port;
  uint16_t SDA_Pin;
  uint32_t timeout;
} IIC_Hardware_Handle;

void IIC_Hardware_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin);

IIC_Device IIC_Hardware_Init(IIC_Hardware_Handle *handle);

// #ifndef IIC_Session

// #define IIC_Session(self) for (uint8_t flag = self->Start(self); flag; flag = self->Stop(self))

// #endif

#ifdef __cplusplus
}
#endif

#endif /* __IIC_H */