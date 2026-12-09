// ---------------------------------------------------------------------------
// digitalInput.cpp
//    
// Created: 9/2/2015
// ---------------------------------------------------------------------------

#include "digitalInput.h"
#include <stdio.h>   // for NULL
#include "hardwareDefines.h"
#include "errorHandler.h"
#include "systemMonitor.h"

extern ErrorHandler* g_errorHandler;

DigitalInput::DigitalInput( PCF8575 *const ioExpander ) :
  _iox(ioExpander),
  _device(Device::TI_16BIT_IOX)
{};
DigitalInput::DigitalInput() :
  _device(Device::GPIOdev)
{};

DigitalInput::State DigitalInput::state() {
  State retState = LOW;

  switch(_device){
    case GPIOdev:
      retState =  (State)HAL_GPIO_ReadPin(_gpioPort, _gpioPin);
      break;

    case TI_16BIT_IOX:
      bool dataBit;
      if(_iox != nullptr){
        _iox->getBit(_gpioPin,dataBit);
        retState = dataBit ? HIGH : LOW;
      }
      break;

    default:
      g_sysMon->printf("DigitalInput device = %d not supported\r", _device);
      break;

  }
  return retState;
} 

void DigitalInput::setInterruptTrigger(Edge trigger) {
  if (!_isInterruptCapable) {
    return;
  }
  // mode setting
  if (trigger != _currentTrigger) {
    uint32_t gpioMode;
    switch (trigger) {
      case RISING:
        gpioMode = GPIO_MODE_IT_RISING;
        break;
      case FALLING:
        gpioMode = GPIO_MODE_IT_FALLING;
        break;
      case NONE:
      default:
        gpioMode = GPIO_MODE_INPUT;
        break;
    }
#if 0
    // If this becomes relevent, 
    // pullup/pulldown setting
    uint32_t gpioPullType;
    switch (_pullupType) {
      case PULL_UP:
        gpioPullType = GPIO_PULLUP;
        break;
      case PULL_DOWN:
        gpioPullType = GPIO_PULLDOWN;
        break;
      case NO_PULL:
      default:
        gpioPullType = GPIO_NOPULL;
        break;
    }
#endif
    // deinitialize the GPIO -- return it to default powerup state
    HAL_GPIO_DeInit(_gpioPort, _gpioPin);
    // re-initialize in new configuration
    GPIO_InitTypeDef gpioInitStruct;
    gpioInitStruct.Pin  = _gpioPin;
    gpioInitStruct.Mode = gpioMode;
    gpioInitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(_gpioPort, &gpioInitStruct);
    // record new trigger status
    _currentTrigger = trigger;
  }
}

