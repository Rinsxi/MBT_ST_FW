// ---------------------------------------------------------------------------
// switch.cpp
//    
// Created: 8/26/2015
// ---------------------------------------------------------------------------

#include "switch.h"
#include <stdio.h>   // for NULL
#include "errorHandler.h"

extern ErrorHandler* g_errorHandler;


Switch::Switch(Switch::Name name, bool activeHigh) 
  : _digitalOutput(NULL),
    _faultDetectInput(NULL),
    _faultDetection(NONE)
{
  switch (name) {
    case SWITCH_0:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_0, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_1:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_1, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_2:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_2, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_3:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_3, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_4:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_4, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_5:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_5, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_6:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_6, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_7:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_7, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_8:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_8, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_9:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_9, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    case SWITCH_12:
      _digitalOutput      = new DigitalOutput(DigitalOutput::DIGITAL_OUTPUT_12, activeHigh);
      _faultDetectInput   = NULL;
      _faultDetection     = NONE;
      break;
    default:
      g_errorHandler->registerError(ErrorHandler::INVALID_OPTION_IN_SWITCH_STMT, 
                                    __FILE__, __LINE__);
  }
}

Switch::FaultState Switch::faultState() {
  FaultState faultState;
  if (_faultDetection == NONE) {
    faultState = FAULT_INFO_UNAVAILABLE;
  } else {
    DigitalInput::State gpioState = _faultDetectInput->state();
    if (gpioState == DigitalInput::LOW) {
      faultState = (_faultDetection == INDIVIDUAL) ? FAULT : POSSIBLE_FAULT;
    } else {
      faultState = NO_FAULT;
    }
  }
  return faultState;
}

void Switch::enable() {
  if (_digitalOutput) {
    _digitalOutput->enable();
    _state=On;
  }
}

void Switch::disable() {
  if (_digitalOutput) {
    _digitalOutput->disable();
    _state=Off;
  }
}
