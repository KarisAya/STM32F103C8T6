#include "DISP7SEG.h"

#include <string.h>

static int itoa(int num, int base, char *arr) {
  if (num == 0) {
    arr[0] = 0;
    return 0;
  }
  num = num > 0 ? num : -num;
  int i = 0;
  while (num != 0) {
    arr[i++] = num % base;
    num = num / base;
  }
  return i;
}
const uint8_t SEG_TABLE[][7] = {
    {1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 0, 0, 0, 0},
    {1, 1, 0, 1, 1, 0, 1},
    {1, 1, 1, 1, 0, 0, 1},
    {0, 1, 1, 0, 0, 1, 1},
    {1, 0, 1, 1, 0, 1, 1},
    {1, 0, 1, 1, 1, 1, 1},
    {1, 1, 1, 0, 0, 0, 0},
    {1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 0, 1, 1},
    {0, 0, 0, 0, 0, 0, 0},
    {1, 0, 0, 1, 1, 1, 1},
};

void DISP7SEG_Display(DISP7SEG *self, uint32_t num) {
  memset(self->display_buf, 10, sizeof(self->display_buf));
  itoa(num, 10, (char *)self->display_buf);
}

void DISP7SEG_Clear(DISP7SEG *self) {
  memset(self->display_buf, 10, sizeof(self->display_buf));
}

// 核心：定时器中断刷新逻辑
void DISP7SEG_Refresh_ISR(DISP7SEG *self) {
  HAL_GPIO_WritePin(self->DIG[self->current_scan_idx].Port, self->DIG[self->current_scan_idx].Pin, self->DIG_CLOSE);
  ++self->current_scan_idx;
  self->current_scan_idx %= self->DIG_Size;
  const uint8_t *c = SEG_TABLE[self->display_buf[self->current_scan_idx]];
  HAL_GPIO_WritePin(self->A.Port, self->A.Pin, c[0] ? self->SEG_OPEN : self->SEG_CLOSE);
  HAL_GPIO_WritePin(self->B.Port, self->B.Pin, c[1] ? self->SEG_OPEN : self->SEG_CLOSE);
  HAL_GPIO_WritePin(self->C.Port, self->C.Pin, c[2] ? self->SEG_OPEN : self->SEG_CLOSE);
  HAL_GPIO_WritePin(self->D.Port, self->D.Pin, c[3] ? self->SEG_OPEN : self->SEG_CLOSE);
  HAL_GPIO_WritePin(self->E.Port, self->E.Pin, c[4] ? self->SEG_OPEN : self->SEG_CLOSE);
  HAL_GPIO_WritePin(self->F.Port, self->F.Pin, c[5] ? self->SEG_OPEN : self->SEG_CLOSE);
  HAL_GPIO_WritePin(self->G.Port, self->G.Pin, c[6] ? self->SEG_OPEN : self->SEG_CLOSE);
  HAL_GPIO_WritePin(self->DP.Port, self->DP.Pin, self->dot[self->current_scan_idx] ? self->SEG_OPEN : self->SEG_CLOSE);
  HAL_GPIO_WritePin(self->DIG[self->current_scan_idx].Port, self->DIG[self->current_scan_idx].Pin, self->DIG_OPEN);
}

void DISP7SEG_Init(DISP7SEG *self, GPIO_PinState DIG_mode) {
  GPIO_PinState temp = DIG_mode == GPIO_PIN_SET ? GPIO_PIN_RESET : GPIO_PIN_SET;
  self->DIG_OPEN = DIG_mode;
  self->DIG_CLOSE = temp;
  self->SEG_OPEN = temp;
  self->SEG_CLOSE = DIG_mode;
  memset(self->dot, 0, sizeof(self->dot));
  self->Display = DISP7SEG_Display;
  self->Clear = DISP7SEG_Clear;
  self->Refresh_ISR = DISP7SEG_Refresh_ISR;
}
void DISP7SEG_Setup(DISP7SEG *self) {
  OUTPUT_PP_PIN_Init(self->A, GPIO_NOPULL);
  HAL_GPIO_WritePin(self->A.Port, self->A.Pin, self->SEG_CLOSE);
  OUTPUT_PP_PIN_Init(self->B, GPIO_NOPULL);
  HAL_GPIO_WritePin(self->B.Port, self->B.Pin, self->SEG_CLOSE);
  OUTPUT_PP_PIN_Init(self->C, GPIO_NOPULL);
  HAL_GPIO_WritePin(self->C.Port, self->C.Pin, self->SEG_CLOSE);
  OUTPUT_PP_PIN_Init(self->D, GPIO_NOPULL);
  HAL_GPIO_WritePin(self->D.Port, self->D.Pin, self->SEG_CLOSE);
  OUTPUT_PP_PIN_Init(self->E, GPIO_NOPULL);
  HAL_GPIO_WritePin(self->E.Port, self->E.Pin, self->SEG_CLOSE);
  OUTPUT_PP_PIN_Init(self->F, GPIO_NOPULL);
  HAL_GPIO_WritePin(self->F.Port, self->F.Pin, self->SEG_CLOSE);
  OUTPUT_PP_PIN_Init(self->G, GPIO_NOPULL);
  HAL_GPIO_WritePin(self->G.Port, self->G.Pin, self->SEG_CLOSE);
  OUTPUT_PP_PIN_Init(self->DP, GPIO_NOPULL);
  HAL_GPIO_WritePin(self->DP.Port, self->DP.Pin, self->SEG_CLOSE);
  for (int i = 0; i < self->DIG_Size; ++i) {
    OUTPUT_PP_PIN_Init(self->DIG[i], GPIO_NOPULL);
    HAL_GPIO_WritePin(self->DIG[i].Port, self->DIG[i].Pin, self->DIG_CLOSE);
  }
  DISP7SEG_Clear(self);
}