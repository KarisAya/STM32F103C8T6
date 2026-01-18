#ifndef __MPU6050_H
#define __MPU6050_H

#ifdef __cplusplus
extern "C" {
#endif

#include "IIC.h"

typedef struct MPU6050 {
  IIC_Device i2c;
  GPIO_TypeDef *AD0_Port;
  uint16_t AD0_Pin;
  uint16_t Address;
  void (*AddressUpdate)(struct MPU6050 *self);

} MPU6050;

MPU6050 MPU6050_Init(IIC_Device i2c);

#ifdef __cplusplus
}
#endif

#endif /* __MPU6050_H */
