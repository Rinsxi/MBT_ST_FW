// ---------------------------------------------------------------------------
// swPwm.h
//    
// Description: SW (long period) pwm output
//
// Created: 9/12/2016
// ---------------------------------------------------------------------------

#pragma once

#include "digitalOutput.h"
#include "units.h"
#include "constants.h"
#include "acVoltage.h"

class SwPwm {
  public:
  enum Name {
    AIR_OUTPUT,
    AUX_OUTPUT,
    NUM_HEATER_OUTPUTS,
  };

public:
  SwPwm(Name name, DigitalOutput *outputPin, bool enable, AcVoltage* acVoltage = nullptr);
  ~SwPwm() {};

  void      ISR();

  //setters
  void      setDutyCycle(const uint16_t pct);
  void      setMaxDutyCycle(const uint16_t pct);

  void      setDutyCycleAPI(const uint16_t pct );
  void      setExternalHeaterControl( bool const val )
  {
    _enablePidUpdates = val;
  }

  //getters
  uint16_t  getMaxDutyCycle();
  uint16_t  getDutyCycle();

  void disablePWM(void);
  void enablePWM(void);
  bool isSwitching() { return _isSwitching; };


private:
  void      setDutyCycleCore(const uint16_t pct);

  // Constants
  static const uint16_t  _maxCount = 1000;
  static const uint16_t ZERO_DUTY_THRESHOLD = (uint16_t)((float)_maxCount * 0.02f); // 2% duty cycle or less is effectively zero


  // Vars
  DigitalOutput *_output;
  bool          _enable;
  AcVoltage     *_acVoltage;

  uint16_t _maxDuty;
  uint16_t _cycleNdx;
  uint16_t _pwmPct, _setVal;
  void      _on(bool);
  /* override output state regardless of PWM enabled/disabled */
  void overrideOutput(bool state);
  const bool DEFAULT_STATE = false;
  bool _isSwitching {false};

  bool    _enablePidUpdates {true};// enable PID updates for setDutyCycle()

};
