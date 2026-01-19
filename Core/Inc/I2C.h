#ifndef __I2C_H
#define __I2C_H

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"  // IWYU pragma: keep
typedef struct I2C_Device {
  void *handle;
  uint8_t address;
  void (*Write)(struct I2C_Device *self, uint8_t *bytes, uint8_t length);
  void (*Read)(struct I2C_Device *self, uint8_t *bytes, uint8_t length);
} I2C_Device;

typedef struct I2C_Software_Handle {
  GPIO_TypeDef *SCL_Port;
  uint16_t SCL_Pin;
  GPIO_TypeDef *SDA_Port;
  uint16_t SDA_Pin;
  uint32_t delay;
  void (*I2C_Delay)(uint32_t delay);
} I2C_Software_Handle;

void I2C_Software_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin);

I2C_Device I2C_Software_Init(I2C_Software_Handle *handle);

typedef struct I2C_Hardware_Handle {
  I2C_HandleTypeDef hi2c;
  GPIO_TypeDef *SCL_Port;
  uint16_t SCL_Pin;
  GPIO_TypeDef *SDA_Port;
  uint16_t SDA_Pin;
  uint32_t timeout;
} I2C_Hardware_Handle;

void I2C_Hardware_PIN_Init(GPIO_TypeDef *GPIOx, uint16_t Pin);

I2C_Device I2C_Hardware_Init(I2C_Hardware_Handle *handle);

// #ifndef I2C_Session

// #define I2C_Session(self) for (uint8_t flag = self->Start(self); flag; flag = self->Stop(self))

// #endif

#ifdef __cplusplus
}
#endif

#endif /* __I2C_H */