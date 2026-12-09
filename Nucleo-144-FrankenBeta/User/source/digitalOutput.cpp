// ---------------------------------------------------------------------------
// digitalOutput.cpp
//
// Created: 9/2/2015, refactored 11/30/2023
// ---------------------------------------------------------------------------

#include <stdio.h>   // for NULL
                     //
#include "digitalOutput.h"
#include "systemMonitor.h"


DigitalOutput::DigitalOutput(
    GPIO const name,
    Name const nameLegacy,
    bool const activeOutputState,
    bool const initialState,
    OutputType const outputType
    ) 
  :
  _name(name),
  _nameLegacy(nameLegacy),
  _gpioPort(nullptr),
  _activeHigh(activeOutputState),
  _initialState(initialState),
  _outputType(outputType)
{

  if( name != GPIO::Invalid )
  {
    _gpioPort = StmGpio::port(_name);
    _gpioPin  = StmGpio::pin(_name);
#if false
    g_sysMon->printf( "DigitalOutput port GPIO %d, 0x%08x, pin 0x%04x\r",
        int(_name),
        uint32_t(_gpioPort),
        int(_gpioPin)
        );
#endif
  }
  else if( nameLegacy != Name::Invalid )
  {
    portPinLegacy( _nameLegacy );
    if( 41 >= _nameLegacy )
    {
#if false
      g_sysMon->printf( "DigitalOutput port Name %d, 0x%08x, pin 0x%04x\r",
          int(_nameLegacy),
          uint32_t(_gpioPort),
          int(_gpioPin)
          );
#endif
    };
  }
  else
  {
    g_sysMon->printf("DigitalOutput: no valid Name found\r");
  }
  // Set output to unasserted state
  if(_gpioPort)
  {
    HAL_GPIO_WritePin(_gpioPort, _gpioPin, 
        _activeHigh ? GPIO_PIN_RESET : GPIO_PIN_SET);

    _configurePin();
  }
}

DigitalOutput::DigitalOutput(GPIO const name) :
  DigitalOutput::DigitalOutput(name, true ) {}

DigitalOutput::DigitalOutput( GPIO const name, bool const activeOutputState) :
  DigitalOutput::DigitalOutput(name, activeOutputState, false) {}

DigitalOutput::DigitalOutput( GPIO const name, bool const activeOutputState, bool const initialOutputState) :
  DigitalOutput::DigitalOutput(name, activeOutputState, initialOutputState, OUTPUT_PUSH_PULL) {}

DigitalOutput::DigitalOutput( GPIO const name, bool const activeOutputState, bool const initialOutputState, OutputType const outputType) :
  DigitalOutput::DigitalOutput(name, Name::Invalid, activeOutputState, initialOutputState, outputType) {}

DigitalOutput::DigitalOutput(Name const name) :
  DigitalOutput::DigitalOutput(name, true ) {}

DigitalOutput::DigitalOutput( Name const name, bool const activeOutputState) :
  DigitalOutput::DigitalOutput(name, activeOutputState, false) {}

DigitalOutput::DigitalOutput( Name const name, bool const activeOutputState, bool const initialOutputState ) :
  DigitalOutput::DigitalOutput(name, activeOutputState, initialOutputState, OUTPUT_PUSH_PULL) {}

DigitalOutput::DigitalOutput( Name const name, bool const activeOutputState, bool const initialOutputState, OutputType const outputType ) :
  DigitalOutput::DigitalOutput(GPIO::Invalid, name, activeOutputState, initialOutputState, outputType) {}


void DigitalOutput::set() {
  if (_gpioPort) {
    HAL_GPIO_WritePin(_gpioPort, _gpioPin, GPIO_PIN_SET);
  } 
}

void DigitalOutput::reset() {
  if (_gpioPort) {
    HAL_GPIO_WritePin(_gpioPort, _gpioPin, GPIO_PIN_RESET);
  } 
}


void
DigitalOutput::_configurePin(){
  GPIO_InitTypeDef GPIO_InitStruct;
  // Set the pin default value first
  disable();  // Set to the disabled state
  if(_gpioPort){

    GPIO_InitStruct.Pin = _gpioPin;

    if( OUTPUT_PUSH_PULL == _outputType )
    {
      GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    }else
    {
      GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    }

    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    // Set the initial state before we enable the output
    if(_initialState){
      this->enable();
    }else{
      this->disable();
    }

    HAL_GPIO_Init(_gpioPort, &GPIO_InitStruct);
  }
}

void
DigitalOutput::enable() {
  if (_activeHigh) {
    set();
  }else{
    reset();
  }
}

void
DigitalOutput::disable() {
  if (_activeHigh) {
    reset();
  }else{
    set();
  }
}

// read the value of the pin, can be useed for diagnostics (grounded pin, etc.)
bool
DigitalOutput::pinState(){
  bool pin = false;
  if( _gpioPort ){
    pin = HAL_GPIO_ReadPin(_gpioPort, _gpioPin) == GPIO_PIN_SET;
  }
  return _activeHigh ? pin : not pin;
}

