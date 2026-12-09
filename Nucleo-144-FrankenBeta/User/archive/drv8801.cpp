
// ---------------------------------------------------------------------------
// drv8801.cpp
//
// Description: TI DRV8801 half bridge motor driver
//
// Created: 2021-02-18
// ---------------------------------------------------------------------------

#include "drv8801.h"

/*
 * DRV8801 constructor
 */
DRV8801::DRV8801(
      char * const          nameStr,
      HwPwm * const         hwPwm,
      DigitalOutput * const phaseOutput
      ) :
  _nameStr(nameStr),
  _hwPwm(hwPwm),
  _phaseOutput(phaseOutput),
  _state(Off),
  _newPwm(0), _pwm(_newPwm),
  _newPhase(true), _phase(_newPhase),
  _maxOnSpeed(1000),
  _logLevel(DefaultLogLevel)
{
  if(_phaseOutput){
    _phaseOutput->state(_phase);
  }
}

/**
 * Setting the DRV8801 state using _hwpwm
 *
 */
Motor::Status DRV8801::setState(State state, int const speed)
{

  Status retStatus = Success;

  switch(state){
    case On:
      {
        int speedIn = speed;
        // On and speed 0 makes no sense, work around the interface
        if( 0 == speedIn ){
          speedIn = _maxOnSpeed;
        }
        _state = state;
        retStatus = setSpeed( speedIn );
      }
      break;

    case Off:
      _state = state;
      retStatus = setSpeed( 0 );
      break;

    case Forward:
      // pollTask() must handle so we change direction iff speed is zero
      _newPhase = true;
      if( 0 == _pwm ){
        _phase = true;
        _state = Forward;
        if( _phaseOutput ){_phaseOutput->on(); };
      }
      break;

    case Reverse:
      _newPhase = false;
      if( 0 == _pwm ){
        _phase = false;
        _state = Reverse;
        if( _phaseOutput ){_phaseOutput->off(); };
      }
      break;

    default:
      g_sysMon->printf("%s Unsupported command\r", nameStr() );
      retStatus = NotSupported;
      break;
  }

  return retStatus;
}

/**
 * Set PWM duty cycle using _hwpwm
 * Speed is actually duty-cycle * 10
 *
 */
Motor::Status
DRV8801::setSpeed( int const speed ){
  Status retStatus = Success;

  _newPwm = Units::bound( speed, DefaultOffSpeed, _maxOnSpeed );
  _tick = 0;
  // let pollTask() do the work....

  if( 3 <= _logLevel && (_hwPwm || _phaseOutput) ){
    if( _newPwm > DefaultOffSpeed ){
      bool phase = _phase;
      g_sysMon->printf("%s ON %s, target =%4d,actual =%4d\r",
          nameStr(),
          phase ? "Forward" : "Reverse",
          _newPwm,
          _pwm);
    }else{
      g_sysMon->printf("%s %s\r", nameStr(), DefaultOffSpeed == _pwm ? "OFF" : "Stopping" );
    }
  }

  return retStatus;
}

Motor::Status
DRV8801::maxOnSpeed( int const maxOnSpeed ){

  Status retStatus = Success;

  int newMaxOnSpeed;
  newMaxOnSpeed = Units::max( maxOnSpeed,    0 );
  newMaxOnSpeed = Units::min( maxOnSpeed, 1000 );

  _maxOnSpeed = newMaxOnSpeed;

  if( _pwm > _maxOnSpeed ){
    retStatus = setSpeed( _maxOnSpeed );
  }
  return retStatus;
}

void
DRV8801::pollTask(){

  if( _newPwm == _pwm )
  {
    // We can only reverse directions if we are stopped
    // Only do it here since we've had at least one tick of 0 speed
    if( _newPhase != _phase && 0 == _pwm ){
      _phase = _newPhase;
      if( _phase ){
        _state = Forward;
        if( _phaseOutput ){_phaseOutput->on(); };
      }else{
        _state = Reverse;
        if( _phaseOutput ){_phaseOutput->off(); };
      }
    }
    return;
  };

  int deltaPwm = _newPwm - _pwm;

  if( deltaPwm > 0 ){
    // add the increment needed this tick, but be sure
    // not to exceed the _newPwm
    // Since _newPwm has been qualified to be in range,
    // not need for further checking
    _pwm = _pwm + pwmChangePerTick( _accelTime_ms );
    _pwm = Units::max( _pwm, DefaultMinOnSpeed );
    _pwm = Units::min( _pwm, _newPwm );
  }else{
    _pwm = _pwm - pwmChangePerTick( _decelTime_ms );
    _pwm = Units::max( _pwm, _newPwm );
  }

  if( _hwPwm ){
    _hwPwm->setDutyCycle( float(_pwm) );
    if(   5 <= _logLevel
      || (4 <= _logLevel && _pwm == _newPwm)
      ){
      g_sysMon->printf( "%s%5dms _pwm=%4d\r", nameStr(), _tick * PollPeriod_ms, _pwm );
    }
  }
  _tick++;
}
