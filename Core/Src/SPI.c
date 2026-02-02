#include "SPI.h"

static inline void SPI_Device_Start(SPI_Device *self) {
  HAL_GPIO_WritePin(self->CS.Port, self->CS.Pin, GPIO_PIN_RESET);
}

static inline void SPI_Device_Stop(SPI_Device *self) {
  HAL_GPIO_WritePin(self->CS.Port, self->CS.Pin, GPIO_PIN_SET);
}

static inline uint8_t SPI_SoftWare_Device_SwapByte(SPI_Device *self, uint8_t byte) {
  uint8_t receive_byte = 0b00000000;
  for (uint8_t mask = 0x80; mask != 0x00; mask >>= 1) {
    HAL_GPIO_WritePin(self->DIN.Port, self->DIN.Pin, !!(byte & mask));
    HAL_GPIO_WritePin(self->CLK.Port, self->CLK.Pin, GPIO_PIN_SET);
    receive_byte <<= 1;
    receive_byte |= !!HAL_GPIO_ReadPin(self->DOUT.Port, self->DOUT.Pin);
    HAL_GPIO_WritePin(self->CLK.Port, self->CLK.Pin, GPIO_PIN_RESET);
  }
  return receive_byte;
}

void SPI_SoftWare_Device_Receive(SPI_Device *self, uint8_t *bytes, uint32_t size) {
  for (uint32_t i = 0; i < size; ++i) bytes[i] = SPI_SoftWare_Device_SwapByte(self, 0xFF);
}

void SPI_SoftWare_Device_Transmit(SPI_Device *self, uint8_t *bytes, uint32_t size) {
  for (uint32_t i = 0; i < size; ++i) SPI_SoftWare_Device_SwapByte(self, bytes[i]);
}

void SPI_SoftWare_Device_TransmitReceive(SPI_Device *self, uint8_t *tx_bytes, uint8_t *rx_bytes, uint32_t size) {
  for (uint32_t i = 0; i < size; ++i) rx_bytes[i] = SPI_SoftWare_Device_SwapByte(self, tx_bytes[i]);
}

void SPI_HardWare_Device_Receive(SPI_Device *self, uint8_t *bytes, uint32_t size) {
  HAL_SPI_Receive(self->SPI, bytes, size, self->timeout * size);
}

void SPI_HardWare_Device_Transmit(SPI_Device *self, uint8_t *bytes, uint32_t size) {
  HAL_SPI_Transmit(self->SPI, bytes, size, self->timeout * size);
}

void SPI_HardWare_Device_TransmitReceive(SPI_Device *self, uint8_t *tx_bytes, uint8_t *rx_bytes, uint32_t size) {
  HAL_SPI_TransmitReceive(self->SPI, tx_bytes, rx_bytes, size, self->timeout * size);
}

void SPI_Device_Init(SPI_Device *self, SPI_HandleTypeDef *HardwareSPI) {
  self->Start = SPI_Device_Start;
  self->Stop = SPI_Device_Stop;
  self->timeout = self->timeout > 0 ? self->timeout : 10;
  self->SPI = HardwareSPI;
  if (HardwareSPI == NULL) {
    self->Receive = SPI_SoftWare_Device_Receive;
    self->Transmit = SPI_SoftWare_Device_Transmit;
    self->TransmitReceive = SPI_SoftWare_Device_TransmitReceive;
  } else {
    self->Receive = SPI_HardWare_Device_Receive;
    self->Transmit = SPI_HardWare_Device_Transmit;
    self->TransmitReceive = SPI_HardWare_Device_TransmitReceive;
  }
}

void SPI_Device_Setup(SPI_Device *self) {
  if (self->SPI == NULL) {
    OUTPUT_PP_PIN_Init(self->CS, GPIO_NOPULL);
    HAL_GPIO_WritePin(self->CS.Port, self->CS.Pin, GPIO_PIN_SET);
    OUTPUT_PP_PIN_Init(self->CLK, GPIO_NOPULL);
    HAL_GPIO_WritePin(self->CLK.Port, self->CLK.Pin, GPIO_PIN_RESET);
    if (self->DOUT.Port != NULL) INPUT_PIN_Init(self->DOUT, GPIO_NOPULL);
    if (self->DIN.Port != NULL) OUTPUT_PP_PIN_Init(self->DIN, GPIO_NOPULL);
  } else {
    OUTPUT_PP_PIN_Init(self->CS, GPIO_NOPULL);
    HAL_GPIO_WritePin(self->CS.Port, self->CS.Pin, GPIO_PIN_SET);
    AF_PP_PIN_Init(self->CLK, GPIO_NOPULL);
    if (self->DOUT.Port != NULL) INPUT_PIN_Init(self->DOUT, GPIO_NOPULL);
    if (self->DIN.Port != NULL) AF_PP_PIN_Init(self->DIN, GPIO_NOPULL);
  }
}