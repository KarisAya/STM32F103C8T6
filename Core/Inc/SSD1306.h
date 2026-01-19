#ifndef __SSD1306_H
#define __SSD1306_H

#ifdef __cplusplus
extern "C" {
#endif

#include "I2C.h"

typedef struct SSD1306 {
  I2C_Device* i2c;
  uint8_t Line;
  uint8_t Column;

  void (*FullScreen)(struct SSD1306* self);
  void (*Clear)(struct SSD1306* self);
  void (*ClearLine)(struct SSD1306* self, uint8_t Line);
  void (*Backspace)(struct SSD1306* self, uint8_t n);
  void (*PrintChar)(struct SSD1306* self, char Char);
  void (*PrintFormat)(struct SSD1306* self, char* String, ...);

} SSD1306;

SSD1306 SSD1306_Init(I2C_Device* i2c);

#ifdef __cplusplus
}
#endif

#endif /* __SSD1306_H */
