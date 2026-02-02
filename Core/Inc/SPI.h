#ifndef __SPI_H
#define __SPI_H

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"  // IWYU pragma: keep

typedef struct SPI_Device {
  PinType CS;
  PinType CLK;
  PinType DIN;
  PinType DOUT;
  uint16_t timeout;                        ///< 超时时间
  SPI_HandleTypeDef *SPI;                  ///< 硬件模式 SPI Handle
  void (*Start)(struct SPI_Device *self);  ///< 选择从机设备
  void (*Stop)(struct SPI_Device *self);   ///< 停止选择从机设备
  /**
   * @brief SPI 发送数据方法
   *
   * @param bytes 发送的字节数组指针
   * @param size 发送的字节数
   */
  void (*Transmit)(struct SPI_Device *self, uint8_t *bytes, uint32_t size);
  /**
   * @brief SPI 接收数据方法
   *
   * @param bytes 接收到的字节数组指针
   * @param size 接收到的字节数
   */
  void (*Receive)(struct SPI_Device *self, uint8_t *bytes, uint32_t size);
  /**
   * @brief SPI 发送接收数据方法
   *
   * @param tx_bytes 发送的字节数组指针
   * @param rx_bytes 接收到字节数组指针
   * @param size 收发字节数
   */
  void (*TransmitReceive)(struct SPI_Device *self, uint8_t *tx_bytes, uint8_t *rx_bytes, uint32_t size);
} SPI_Device;

void SPI_Device_Init(SPI_Device *self, SPI_HandleTypeDef *HardwareSPI);

void SPI_Device_Setup(SPI_Device *self);

#ifdef __cplusplus
}
#endif

#endif /* __SPI_H */