// ---------------------------------------------------------------------------
// swPwm.cpp
//    
// Created: 9/12/2016
// ---------------------------------------------------------------------------

#include "errorHandler.h"
#include "swPwm.h"
#include "kiosk.h" // +JME
#include "config.h"
#include "constants.h"

extern ErrorHandler* g_errorHandler;


// This scheme implements 0-100% for each heater (or 0-200% for the system).
// - if the sum of both heaters is <= 100% then they are NOT stacked!
/*
 * |    -    -    -    -    -    ...    |        <catHeater>
 *                                               <rstHeater>      |    ...    -    -    -    -    -    |
 * +---------+---------+---------+---------+---------+---------+---------+---------+---------+---------+
 * 0         10       20        30        40        50        60        70        80        90        100 %
*/

/*
 *
 */
SwPwm::SwPwm(Name name, DigitalOutput *outputPin, bool enable, AcVoltage *acVoltage )
  : _pwmPct(0),
    _setVal(0),
    _maxDuty(1000),
    _enable(enable),
    _cycleNdx(0),
    _acVoltage(acVoltage),
    _output(outputPin)
{
    this->setMaxDutyCycle(_maxDuty);
    this->setDutyCycle(0);
}

void
SwPwm::setDutyCycle(const uint16_t pct)
{
  if( _enablePidUpdates ){
    setDutyCycleCore( pct );
  }
}

void
SwPwm::setDutyCycleAPI(const uint16_t pct )
{
  _enablePidUpdates = false;

  setDutyCycleCore( pct );
}

void SwPwm::ISR()
{
  if(Constants::enableHeaters(Config::id()))
  {

    if(_pwmPct  == 0)
    {
      if(_cycleNdx == 0)
      {
        /* if duty cycle is 0, make sure output is off at the start of the cycle */
        _on(false);
      }
      else
      {
        /* do nothing */
      }
    }
    else
    {
      if( _cycleNdx == 0 )
      {
          /* if we are at the start of a cycle and duty is not 0, turn on output */
          _on(true);
      }
      else if(  _cycleNdx == _pwmPct)
      {
        /* if we are at the end of the on portion of the cycle turn off */
        _on(false);
      }
      else
      {
        /* do nothing the rest of the time  */
      }
    }
  }
  else
  {
    /* if heaters are disabled turn off output */
    _on(false);
  }

  /* update cycle counter  */
  _cycleNdx++;
  if (_cycleNdx >= _maxCount)
  {
    bool lowDuty = false;

    /* reset cycle counter to 0 */
    _cycleNdx = 0;

    /* update pwm duty cycle */
    _pwmPct = _setVal;

    /* if duty is below the ZERO_DUTY_THRESHOLD we can make the assumption that we are not switching */
    if( _pwmPct < ZERO_DUTY_THRESHOLD )
    {
      if( _pwmPct > 0 )
      {
        /*
          if duty is greater than 0 but below threshold, we need to invalidate 
          any current measurements.
        */
        lowDuty = true;
      }

      _isSwitching = false;
    }
    else
    {
      _isSwitching = true;
    }
    
    if( _acVoltage)
    {
      /* start AC voltage measurement */
      _acVoltage->startMeasurement(lowDuty);
    }
  }
}

void SwPwm::setMaxDutyCycle(const uint16_t pct) {
  uint16_t pctCopy = pct;
  if (pctCopy > 1000) {
    pctCopy = 1000; // units are 0.1%
  }
  _maxDuty = pctCopy;
  if (_setVal > pctCopy) _setVal = pctCopy;
}

uint16_t SwPwm::getMaxDutyCycle(void) {
  return(_maxDuty);
}

uint16_t SwPwm::getDutyCycle() {
  uint16_t rc = 0;
  rc = _setVal;
  return(rc);
}

void
SwPwm::_on(bool on){
  if(_enable){
    if(on){
      _output->set();
    }else{
      _output->reset();
    }
  }
}

void SwPwm::overrideOutput(bool state)
{
  if(state)
  {
    _output->set();
  }
  else
  {
    _output->reset();
  }
}

void SwPwm::setDutyCycleCore(const uint16_t pct) {
  uint16_t pctCopy = pct;
  if (pctCopy > _maxDuty) {
    pctCopy = _maxDuty; // units are 0.1%
  }

  _setVal = pctCopy;
}

void SwPwm::disablePWM(void)
{
  /* disable PWM and set to default state */
  _enable = false;
  
  /* default state might be high or low*/
  overrideOutput(DEFAULT_STATE);
}

void SwPwm::enablePWM(void)
{
  /* set to default state before enabling */
  overrideOutput(DEFAULT_STATE);
  
  _enable = true;
}

