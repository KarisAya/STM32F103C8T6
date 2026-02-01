#include "MotorDrive.h"

static void MotorDrive_Forward(MotorDrive *self) {
  HAL_GPIO_WritePin(self->IN1.Port, self->IN1.Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(self->IN2.Port, self->IN2.Pin, GPIO_PIN_RESET);
}

static void MotorDrive_Backward(MotorDrive *self) {
  HAL_GPIO_WritePin(self->IN1.Port, self->IN1.Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(self->IN2.Port, self->IN2.Pin, GPIO_PIN_SET);
}

static void MotorDrive_Stop(MotorDrive *self) {
  HAL_GPIO_WritePin(self->IN1.Port, self->IN1.Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(self->IN2.Port, self->IN2.Pin, GPIO_PIN_RESET);
}

static void MotorDrive_Brake(MotorDrive *self) {
  HAL_GPIO_WritePin(self->IN1.Port, self->IN1.Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(self->IN2.Port, self->IN2.Pin, GPIO_PIN_SET);
}
MotorDrive MotorDrive_Init(PinType IN1, PinType IN2, PinType PWM) {
  return (MotorDrive){
      .IN1 = IN1,
      .IN2 = IN2,
      .PWM = PWM,
      .forward = MotorDrive_Forward,
      .backward = MotorDrive_Backward,
      .stop = MotorDrive_Stop,
      .brake = MotorDrive_Brake,
  };
}