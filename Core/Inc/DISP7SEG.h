#ifndef __DISP7SEG_H
#define __DISP7SEG_H

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"  // IWYU pragma: keep

typedef struct DISP7SEG {
  PinType A;
  PinType B;
  PinType C;
  PinType D;
  PinType E;
  PinType F;
  PinType G;
  PinType DP;
  PinType DIG[10];
  uint16_t DIG_Size;
  GPIO_PinState DIG_OPEN;
  GPIO_PinState DIG_CLOSE;
  GPIO_PinState SEG_OPEN;
  GPIO_PinState SEG_CLOSE;
  uint8_t dot[10];
  uint8_t display_buf[10];
  uint8_t current_scan_idx;
  void (*Display)(struct DISP7SEG *self, uint32_t num);
  void (*Clear)(struct DISP7SEG *self);
  void (*Refresh_ISR)(struct DISP7SEG *self);
} DISP7SEG;

void DISP7SEG_Init(DISP7SEG *self, GPIO_PinState DIG_mode);

void DISP7SEG_Setup(DISP7SEG *self);

#ifdef __cplusplus
}
#endif

#endif /* __DISP7SEG_H */
