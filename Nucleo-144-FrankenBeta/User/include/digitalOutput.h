// ---------------------------------------------------------------------------
// digHout.h
//
// Description: Controls a digital output.
//
// Created: 9/2/2015, refactored 11/30/2023
// ---------------------------------------------------------------------------

#pragma once

#include "stm32f4xx_hal.h"
#include "stmGpio.h"


class DigitalOutput {
public:

#include "digitalOutputLegacy.h"

  enum OutputType {
    OUTPUT_PUSH_PULL,
    OUTPUT_OPEN_DRAIN,
  };

  DigitalOutput(
      GPIO const,
      Name const,
      bool const _activeHigh,
      bool const intialState,
      OutputType const);


  DigitalOutput(GPIO const name);

  DigitalOutput(GPIO const name,
      bool const _activeHigh);

  DigitalOutput(GPIO const name,
      bool const _activeHigh,
      bool const intialState );

  DigitalOutput(GPIO const name,
      bool const _activeHigh,
      bool const intialState,
      OutputType const);

  DigitalOutput(Name const name);

  DigitalOutput(Name const name,
      bool const outputIsActiveHigh);

  DigitalOutput(Name const name,
      bool const outputIsActiveHigh,
      bool const intialState );

  DigitalOutput(Name const name,
      bool const outputIsActiveHigh,
      bool const intialState,
      OutputType const
      );

  ~DigitalOutput() {};

  void enable();
  void disable();

  void on()   { enable(); };
  void off()  { disable(); };

  void state(bool val) {
    if(val){
      enable();
    }else{
      disable();
    }
  };

  bool pinState();

  void activeHigh( const bool val ) { _activeHigh = val;  };
  bool activeHigh()                 { return _activeHigh; };

  void set();     // Set output to high (regardless of active state)
  void reset();   // Reset output to low (regardless of active state)

private:

  GPIO          _name         {GPIO::Invalid};
  Name          _nameLegacy   {Name::Invalid};
  GPIO_TypeDef* _gpioPort     {nullptr};
  uint16_t      _gpioPin      {0};

  bool          _activeHigh   {true};
  bool          _initialState {false};
  OutputType    _outputType   {OUTPUT_PUSH_PULL};

  void          _configurePin();

  // Legacy declaration
};

