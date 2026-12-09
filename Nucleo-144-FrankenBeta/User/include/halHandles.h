// ---------------------------------------------------------------------------
// halHandles.h
//    
// Description: Contains pointers to the various HAL handles created by the
//   Cube.  They are generated as global variables at the top of main.c.  For
//   the sake of minimizing global variables and having a clean interface
//   between the HAL code and the application-level code, we gather them here
//   into a single struct that can be passed to the application-level code at
//   startup.
//
// Created: 9/1/2015
// ---------------------------------------------------------------------------

#pragma once

#include "stm32f4xx_hal.h"

struct HalHandles {
  // UART
  UART_HandleTypeDef* debugUartHandle;
  UART_HandleTypeDef* hostUartHandle;
  UART_HandleTypeDef* bluUartHandle;
  // interrupt timers
  TIM_HandleTypeDef*  oneMsecTimerHandle;
  TIM_HandleTypeDef*  motorInterruptTimer;
  // PWM timers (not necessarily distinct)
  TIM_HandleTypeDef*  tim2PwmHandle;
  TIM_HandleTypeDef*  tim3PwmHandle; //+JME
  TIM_HandleTypeDef*  tim4PwmHandle;
  TIM_HandleTypeDef*  tim9PwmHandle;
  // delay timer
  TIM_HandleTypeDef*  delayTimerHandle;

  TIM_HandleTypeDef*  tim8DecodeHandle;
  TIM_HandleTypeDef*  tim12tachHandle;
  
  TIM_HandleTypeDef*  tim13DrumAgitatorHandle;

  I2C_HandleTypeDef*  i2c1BusHandle;
  I2C_HandleTypeDef*  i2c2BusHandle;
  I2C_HandleTypeDef*  i2c3BusHandle;
   
  SPI_HandleTypeDef*  spi3BusHandle;
  SPI_HandleTypeDef*  spi4BusHandle;

  IWDG_HandleTypeDef* iwdgHandle;
};

