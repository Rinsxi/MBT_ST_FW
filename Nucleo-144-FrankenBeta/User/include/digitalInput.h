// ---------------------------------------------------------------------------
// digitalInput.h
//    
// Description: Manages digital inputs.
//
// Created: 8/26/2015
// ---------------------------------------------------------------------------

#pragma once

#include "stm32f4xx_hal.h"
#include "pcf8575.h"

class DigitalInput {
public:
  enum State {
    LOW  = 0,
    HIGH = 1
  };
  enum Edge {
    FALLING,
    RISING,
    NONE
  };
  
  enum Device {
    GPIOdev = 0,
    TI_16BIT_IOX,
    SMBUS_IOX
  };

  DigitalInput();
  DigitalInput( PCF8575 *const ioExpander);
  ~DigitalInput() {};

  State state();
  bool  logic(){return this->state() == HIGH;};
  virtual void setInterruptTrigger(Edge trigger);

  // warning: calling this function renders the input inoperable; the function
  //   is intended for use only in the event of system power loss
  void eliminateElectricalSneakPath();


protected:
  // components
  GPIO_TypeDef* _gpioPort           = nullptr;
  uint16_t      _gpioPin            = 0;
  bool          _isInterruptCapable = false;

  Device        _device;

  // state
  Edge _currentTrigger;

private:
  // Always defined in constructor
  PCF8575*      _iox;
};

