#ifndef __I2C_H
#define __I2C_H

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"  // IWYU pragma: keep

typedef struct I2C_Device {
  void *handle;
  /// 从机地址 7BIT 模式需要地址 << 1, 10BIT 模式需要原始地址
  uint16_t address;
  /**
   * @brief I2C 设备写入方法
   *
   * @param bytes 发送的字节数组指针
   * @param size 发送的字节数
   */
  void (*Write)(struct I2C_Device *self, uint8_t *bytes, int size);
  /**
   * @brief I2C 设备二次写入方法
   *
   * @param data0 第一次发送的字节数组指针
   * @param size0 第一次发送的字节数，范围 1-2
   * @param data1 第二次发送字节数组指针
   * @param size1 第二次发送的字节数
   */
  void (*MemWrite)(struct I2C_Device *self, uint8_t *data0, int size0, uint8_t *data1, int size1);
  /**
   * @brief I2C 设备读取方法
   *
   * @param bytes 接收字节数组指针
   * @param size 接收的字节数
   */
  void (*Read)(struct I2C_Device *self, uint8_t *bytes, int size);
  /**
   * @brief I2C 设备先写后读方法
   *
   * @param w_data 发送的字节数组指针
   * @param w_size 发送的字节数，范围 1-2
   * @param r_data 接收字节数组指针
   * @param r_size 接收的字节数
   */
  void (*MemRead)(struct I2C_Device *self, uint8_t *w_data, int w_size, uint8_t *r_data, int r_size);
} I2C_Device;

typedef struct I2C_Software_Handle {
  GPIO_TypeDef *SCL_Port;
  uint16_t SCL_Pin;
  GPIO_TypeDef *SDA_Port;
  uint16_t SDA_Pin;
  uint32_t timeout;  ///< 超时时间
  /// 从机地址模式： 7:7位寻址, 10:10位寻址
  uint8_t ADDR_MODE;
  /// 延时函数,需要自行注入。时长为半个周期。
  void (*I2C_Delay)();
} I2C_Software_Handle;

void I2C_Software_Handle_Setup(I2C_Software_Handle *handle);

I2C_Device I2C_Software_Init(I2C_Software_Handle *handle);

typedef struct I2C_Hardware_Handle {
  I2C_HandleTypeDef *hi2c;
  GPIO_TypeDef *SCL_Port;
  uint16_t SCL_Pin;
  GPIO_TypeDef *SDA_Port;
  uint16_t SDA_Pin;
  uint32_t timeout;  ///< 超时时间
} I2C_Hardware_Handle;

void I2C_Hardware_Handle_Setup(I2C_Software_Handle *handle);

I2C_Device I2C_Hardware_Init(I2C_Hardware_Handle *handle);

// #ifndef Session

// #define Session(self) for (uint8_t flag = self->Start(self); flag; flag = self->Stop(self))

// #endif

#ifdef __cplusplus
}
#endif

#endif /* __I2C_H */