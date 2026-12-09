// ---------------------------------------------------------------------------
// pwm.cpp
//    
// Created: 9/3/2015
// ---------------------------------------------------------------------------

#include "hwPwm.h"
#include "halHandles.h"
#include "errorHandler.h"
#include "hardwareDefines.h"
#include "constants.h"
#include "systemMonitor.h"

extern HalHandles*   g_halHandles;
extern ErrorHandler* g_errorHandler;


HwPwm::HwPwm(Name name, TIM_HandleTypeDef *timer, uint32_t channel, uint32_t pwmPeriod, const int16_t lowerLimit, const int16_t upperLimit, const bool invert )
  : _kName(name),
    _timer(timer),
    _channel(channel),
    _pwmPeriod(pwmPeriod),
    _upperLimit(upperLimit),
    _lowerLimit(lowerLimit),
    _useLimits(upperLimit || lowerLimit),
    _invert(invert),
    _target(0),
    _dutyCyclePwm(0)
{

  // start up at 0% duty cycle
  this->setDutyCycle(0.0);
  this->start();
}
  
HwPwm::HwPwm(Name name, TIM_HandleTypeDef *timer, uint32_t channel, uint32_t pwmPeriod, const int16_t lowerLimit, const int16_t upperLimit ) :
  HwPwm::HwPwm(name, timer, channel, pwmPeriod, lowerLimit, upperLimit, true ){}

HwPwm::HwPwm(Name name, TIM_HandleTypeDef *timer, uint32_t channel, uint32_t pwmPeriod, const bool invert ) :
  HwPwm::HwPwm(name, timer, channel, pwmPeriod, 0, 0, invert){}

HwPwm::HwPwm(Name name, TIM_HandleTypeDef *timer, uint32_t channel, uint32_t pwmPeriod ) :
  HwPwm::HwPwm(name, timer, channel, pwmPeriod, 0, 0, true){}

void HwPwm::setDutyCycle(float dutyCycle_pct) {
  if (_timer) {
    float dutyCycleCapped;
    uint32_t pulseLen;

    _target = dutyCycle_pct;

    if (_useLimits) {  
      // +JME scale the PWM setting 
      dutyCycleCapped = dutyCycle_pct;

      int16_t scale = 0;
      scale = _upperLimit - _lowerLimit;
      dutyCycleCapped = (scale * dutyCycleCapped / 1000) + _lowerLimit;
      
      if( dutyCycleCapped < _lowerLimit ){ dutyCycleCapped = _lowerLimit;}
      else if (dutyCycleCapped > _upperLimit) { dutyCycleCapped = _upperLimit; }


      if( _invert ){
        dutyCycleCapped = (1000.0 - dutyCycleCapped);
      }

      pulseLen = int32_t((dutyCycleCapped * _pwmPeriod)/1000.0);

      // pulseLen = (_pwmPeriod + pulseLen) / 20;
    }
    else {
      // place cap and floor on the duty cycle
      dutyCycleCapped = dutyCycle_pct;
      if (dutyCycleCapped < 0) {
        dutyCycleCapped = 0.0;
      } else if (dutyCycleCapped > 1000) {
        dutyCycleCapped = 1000.0;
      }
      // Invert all of these!!!
      if( _invert){
        dutyCycleCapped = 1000.0 - dutyCycleCapped;
      }

      pulseLen = int32_t((dutyCycleCapped * _pwmPeriod)/1000.0);
    }
               
    _dutyCyclePwm = int32_t(dutyCycleCapped);
    __HAL_TIM_SET_COMPARE(_timer, _channel, pulseLen);
  }
}



void HwPwm::start() {
  if (_timer) {
    HAL_StatusTypeDef status;
    status = HAL_TIM_PWM_Start(_timer, _channel);
    if (status != HAL_OK) {
      g_errorHandler->registerError(ErrorHandler::HAL_ERROR_STARTING_PWM,
                                    __FILE__, __LINE__);
    }
  }
}

void HwPwm::stop() {
  if (_timer) {
    HAL_StatusTypeDef status;
    status = HAL_TIM_PWM_Stop(_timer, _channel);
    if (status != HAL_OK) {
      g_errorHandler->registerError(ErrorHandler::HAL_ERROR_STOPPING_PWM,
                                    __FILE__, __LINE__);
    }
  }
}
int32_t HwPwm::getDutyCycle() {

    return(_dutyCyclePwm);
}

void HwPwm::setFrequency(uint32_t periodTicks) {
  if (_timer) {
    __HAL_TIM_SET_AUTORELOAD(_timer, periodTicks);
    __HAL_TIM_SET_COMPARE(_timer, _channel, periodTicks / 2);
  }
}
