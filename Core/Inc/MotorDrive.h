#ifndef __MotorDrive_H
#define __MotorDrive_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"  // IWYU pragma: keep

typedef struct MotorDrive {
  PinType IN1;
  PinType IN2;
  PinType PWM;
  void (*forward)(struct MotorDrive *self);
  void (*backward)(struct MotorDrive *self);
  void (*stop)(struct MotorDrive *self);
  void (*brake)(struct MotorDrive *self);
} MotorDrive;

MotorDrive MotorDrive_Init(PinType IN1, PinType IN2, PinType PWM);

#ifdef __cplusplus
}
#endif

#endif /* __MotorDrive_H */
