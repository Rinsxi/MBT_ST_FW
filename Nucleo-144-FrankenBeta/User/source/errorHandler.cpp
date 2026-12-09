// ---------------------------------------------------------------------------
// errorHandler.cpp
//    
// Created: 9/2/2015
// ---------------------------------------------------------------------------

#include "errorHandler.h"
#include <string.h>
#include "systemMonitor.h"

char ErrorHandler::_errorNameStr[static_cast<uint16_t>(ErrorHandler::NUM_ERRORS)]
                                [static_cast<uint16_t>(ErrorHandler::_kMaxErrorNameLen)];  

ErrorHandler::ErrorHandler() {
  for (int i = 0; i < NUM_ERRORS; i++) {
    _errorCount[i] = 0;
    strcpy(_errorNameStr[i], "NotDefined");
  }
  this->initializeNameTable();
}

void ErrorHandler::registerError(Error e, char* fileName, int lineNum) {
  if (e < NUM_ERRORS) {
    _errorCount[e]++;
    strncpy(_fileName[e], fileName, _kMaxFilenameLen);
    _lineNum[e] = lineNum;
  }
}

bool ErrorHandler::handleErrors() {
  static bool errFlag = false; // make this sticky for better debugging!

  // for now just print them to the debug log
  char str[300];
  if (g_sysMon) {
    for (int i = 0; i < NUM_ERRORS; i++) {
      int cnt = _errorCount[i];
      if (cnt > 0) {
        errFlag = true;
        _errorCount[i] = 0;
        sprintf(str, "%s %d %s %d\r", _errorNameStr[i], cnt,
                                      _fileName[i], _lineNum[i]);
        g_sysMon->printf(str);
      }
    }
  }
  return errFlag;
}

void ErrorHandler::initializeNameTable() {
  strcpy(_errorNameStr[INVALID_OPTION_IN_SWITCH_STMT],
    "InvalidOptionInSwitchStatement");
  strcpy(_errorNameStr[CMD_QUEUE_FULL], "CmdQueueFull");
  strcpy(_errorNameStr[SERIAL_PORT_WRITE_BUFFER_FULL], 
    "SerialPortWriteBufferFull");
  strcpy(_errorNameStr[TOO_MANY_OPTO_OBSERVERS], 
    "TooManyOptoObservers");
  strcpy(_errorNameStr[OPTO_IN_USE_CANNOT_CHANGE_TRIGGER], 
    "OptoInUseCannotChangeTrigger");
  strcpy(_errorNameStr[ATTEMPT_TO_STEP_BEYOND_END_OF_SCHEDULE], 
    "AttemptToStepBeyondEndOfSchedule");
  strcpy(_errorNameStr[INVALID_STEPPER_STATUS_AT_END_OF_MOVE], 
    "InvalidStepperStatusAtEndOfMove");
  strcpy(_errorNameStr[HAL_UART_ERROR], "HalUartError");
  strcpy(_errorNameStr[HAL_ERROR_CHANGING_PWM_DUTY_CYCLE], 
    "HalErrorChangingPwmDutyCycle");
  strcpy(_errorNameStr[HAL_ERROR_STARTING_PWM], 
    "HalErrorStartingPwm");
  strcpy(_errorNameStr[HAL_ERROR_STOPPING_PWM], 
    "HalErrorStoppingPwm");
  strcpy(_errorNameStr[HAL_ERROR_STARTING_TIMER], 
    "HalErrorStartingTimer");
  strcpy(_errorNameStr[HAL_ERROR_STOPPING_TIMER], 
    "HalErrorStoppingTimer");
  strcpy(_errorNameStr[HAL_ERROR_STARTING_ADC], 
    "HalErrorStartingAdc");
}
