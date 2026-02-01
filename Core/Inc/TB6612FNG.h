#ifndef __TB6612FNG_H
#define __TB6612FNG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"  // IWYU pragma: keep

typedef struct {
  PIN_TYPE IN1;
  PIN_TYPE IN2;
  PIN_TYPE PWM;
} TB6612FNG;

#ifdef __cplusplus
}
#endif

#endif /* __TB6612FNG_H */
