#ifndef __I2C_H
#define __I2C_H

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"  // IWYU pragma: keep
typedef struct I2C_Device {
  void *handle;
  uint16_t address;
  void (*Write)(struct I2C_Device *self, uint8_t *bytes, int size);
  void (*Read)(struct I2C_Device *self, uint8_t *bytes, int size);
} I2C_Device;

typedef struct I2C_Software_Handle {
  GPIO_TypeDef *SCL_Port;
  uint16_t SCL_Pin;
  GPIO_TypeDef *SDA_Port;
  uint16_t SDA_Pin;
  uint8_t ADDR_MODE;                  ///< 从机地址模式： 7:7位寻址, 10:10位寻址
  uint32_t delay;                     ///< 延时参数
  void (*I2C_Delay)(uint32_t delay);  ///< 延时函数, 若单片机周期超出设备处理速度，则自行注入延迟函数，搭配 delay 属性控制时间
} I2C_Software_Handle;

I2C_Device I2C_Software_Init(I2C_Software_Handle *handle);

typedef struct I2C_Hardware_Handle {
  I2C_HandleTypeDef *hi2c;
  GPIO_TypeDef *SCL_Port;
  uint16_t SCL_Pin;
  GPIO_TypeDef *SDA_Port;
  uint16_t SDA_Pin;
  uint32_t timeout;  ///< 超时时间
} I2C_Hardware_Handle;

I2C_Device I2C_Hardware_Init(I2C_Hardware_Handle *handle);

// #ifndef I2C_Session

// #define I2C_Session(self) for (uint8_t flag = self->Start(self); flag; flag = self->Stop(self))

// #endif

#ifdef __cplusplus
}
#endif

#endif /* __I2C_H */