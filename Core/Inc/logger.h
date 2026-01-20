#include "SSD1306.h"

SSD1306 logger;

void logger_init(I2C_Device *device) {
  logger = SSD1306_Init(device);
}