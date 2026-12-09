// ---------------------------------------------------------------------------
// solenoid.h
//    
// Description: Contains the Solenoid class.
//
// Created: 2/3/2020
// ---------------------------------------------------------------------------

#pragma once

#include "digitalOutput.h"
#include "delayTimer.h"

class Solenoid {
  public:

  enum SOL_STATES {
    UNKNOWN,
    OPENING,
    OPENED,
    CLOSEING,
    CLOSED
  }; 

  Solenoid(DigitalOutput * );
  Solenoid(DigitalOutput *, uint32_t settle_ms );
  ~Solenoid();

void valveOpen();
void valveClose();
void timeCheckValveClose(uint32_t duration_ms);
SOL_STATES open();

  private:
  DelayTimer _timer;
  DigitalOutput * _valve;
  SOL_STATES _set;
  uint32_t _settle_ms;
};

//eof

