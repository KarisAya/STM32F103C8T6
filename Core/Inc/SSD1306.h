#ifndef __OLED_H
#define __OLED_H

#include "IIC.h"

typedef struct SSD1306 {
  IIC_Device i2c;
  uint8_t Line;
  uint8_t Column;

  void (*Clear)(struct SSD1306* self);
  void (*ClearLine)(struct SSD1306* self, uint8_t Line);
  void (*PrintChar)(struct SSD1306* self, char Char);
  void (*PrintFormat)(struct SSD1306* self, char* String, ...);
} SSD1306;

SSD1306 SSD1306_Init(IIC_Device i2c);

#endif
