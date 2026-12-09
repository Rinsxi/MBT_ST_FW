// ---------------------------------------------------------------------------
// switch.h
//    
// Description: Controls a switch.  This is a digital output with optional
//   fault detection
//
// Created: 8/26/2015
// ---------------------------------------------------------------------------

#pragma once

#include "digitalOutput.h"
#include "digitalInput.h"


class Switch {
public:
  enum Name {
    SWITCH_0                = 0,
    I2C2_SDA                = SWITCH_0,
    SWITCH_1,
    SWITCH_2,
    SWITCH_3,
    SWITCH_4,
    SWITCH_5,
    SWITCH_6,
    SWITCH_7,
    SWITCH_8,
    SWITCH_9,
    SWITCH_12,
    SWITCH_13,
    NUM_SWITCHES,
  };
  enum FaultState {
    NO_FAULT               = 0,
    FAULT                  = 1,
    POSSIBLE_FAULT         = 2,  // fault detected but is ganged with other switches
    FAULT_INFO_UNAVAILABLE = 3
  };

  enum SwitchState {
    Off = 0,
    On  = 1
  };

  Switch(Switch::Name name, bool activeHigh = true);
  ~Switch() {};

  FaultState faultState();
  void enable();
  void disable();

  void on() {enable(); };
  void off() {disable(); };

  SwitchState getState(){return _state;};

  void activeHigh(bool activeHigh)  { _digitalOutput->activeHigh(activeHigh); };
  bool activeHigh()                 { return _digitalOutput->activeHigh();    };
  // intended for use only in the event of system power loss
  void eliminateElectricalSneakPaths();

private:
  enum FaultDetection {
    NONE,
    INDIVIDUAL,
    GANGED_WITH_OTHER_SWITCHES
  };

  SwitchState _state = Off;

  // components
  DigitalOutput* _digitalOutput;
  DigitalInput*  _faultDetectInput;

  // settings
  FaultDetection _faultDetection; 
};

