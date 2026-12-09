// ---------------------------------------------------------------------------
// errorHandler.h
//    
// Description: Handles system errors.
//
// Created: 8/28/2015
// ---------------------------------------------------------------------------

#pragma once

class ErrorHandler {
public:
  enum Error {
    INVALID_OPTION_IN_SWITCH_STMT,
    CMD_QUEUE_FULL,
    SERIAL_PORT_WRITE_BUFFER_FULL,
    TOO_MANY_OPTO_OBSERVERS,
    OPTO_IN_USE_CANNOT_CHANGE_TRIGGER,
    ATTEMPT_TO_STEP_BEYOND_END_OF_SCHEDULE,
    INVALID_STEPPER_STATUS_AT_END_OF_MOVE,
    // errors occurring at HAL level
    HAL_UART_ERROR,
    HAL_ERROR_CHANGING_PWM_DUTY_CYCLE,
    HAL_ERROR_STARTING_PWM,
    HAL_ERROR_STOPPING_PWM,
    HAL_ERROR_STARTING_TIMER,
    HAL_ERROR_STOPPING_TIMER,
    HAL_ERROR_STARTING_ADC,
    BAD_OS_RETURN_VAL,
    NUM_ERRORS
  };

  ErrorHandler();
  ~ErrorHandler() {};

  void registerError(Error e, char* fileName, int lineNum);
  bool handleErrors();

private:
  // constants
  static const int _kMaxErrorNameLen = 40;
  static const int _kMaxFilenameLen = 200;

  // string names of errors
  static char _errorNameStr[NUM_ERRORS][_kMaxErrorNameLen];

  // state
  int  _errorCount[NUM_ERRORS];
  char _fileName[NUM_ERRORS][_kMaxFilenameLen];
  int  _lineNum[NUM_ERRORS];

  // private member functions
  void initializeNameTable();
};
