#ifndef __TB6612FNG_H
#define __TB6612FNG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"  // IWYU pragma: keep

typedef struct {
  PinType IN1;
  PinType IN2;
  PinType PWM;
} TB6612FNG;

#ifdef __cplusplus
}
#endif

#endif /* __TB6612FNG_H */
