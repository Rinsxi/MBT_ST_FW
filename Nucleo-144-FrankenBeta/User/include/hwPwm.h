// ---------------------------------------------------------------------------
// hwpwm.h
//    
// Description: Controls a PWM output line.
//
// Created: 8/24/2015
// ---------------------------------------------------------------------------

#pragma once

#include "constants.h"
#include "stm32f4xx_hal.h"

class HwPwm {
public:
  enum Name {
    COOLER_BLOWER_ALT = 0,
    COOLER_BLOWER     = 1,
    INLET_BLOWER      = 2,
    DRUM_AGITATOR     = 3,
    BEAN_EXIT_UNUSED  = 4,  // deprecated: bean exit removed
    AIR_HEATER        = 5,
    AUX_HEATER        = 6,
    COOLER_AGITATOR   = 7,
    BYPASS_MOTOR      = 8,
    BYPASS_STEPPER    = 9,
    MAIN_BLOWER       = 10,
    NUM_PWM_OUTPUTS,
  };


  HwPwm(Name name, TIM_HandleTypeDef *timer, uint32_t channel, uint32_t pwmPeriod, const int16_t lowerLimit, const int16_t upperLimit, const bool invert );
  HwPwm(Name name, TIM_HandleTypeDef *timer, uint32_t channel, uint32_t pwmPeriod, const int16_t lowerLimit, const int16_t upperLimit );
  HwPwm(Name name, TIM_HandleTypeDef *timer, uint32_t channel, uint32_t pwmPeriod, const bool invert );
  HwPwm(Name name, TIM_HandleTypeDef *timer, uint32_t channel, uint32_t pwmPeriod );
  ~HwPwm() {};

  // Getters
  float   getTarget() {return _target;};
  int32_t getDutyCycle();
  int autoReloadReg() {return __HAL_TIM_GET_AUTORELOAD(_timer);};

  // setters
  void auotReloadReg(const int val) { __HAL_TIM_SET_AUTORELOAD(_timer, val); };
  void setFrequency(uint32_t periodTicks);
  void  setDutyCycle(float dutyCycle_pctx10);

  void start();
  void stop();

private:
  // constants
  const Name    _kName;
  uint32_t      _pwmPeriod;
  const bool    _invert;

  int16_t _lowerLimit, _upperLimit;
  bool _useLimits;

  // components
  TIM_HandleTypeDef* _timer;
  uint32_t           _channel;
  int32_t            _dutyCyclePwm;
  float              _target;


};
