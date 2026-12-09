
// ---------------------------------------------------------------------------
// motorSimple.cpp
//
// Description: Simple Derived Motor class, supporting control such as on/off 
//              or PWM
//
// Created: 2021-01-18, renamed from coolerAgitator on 2023-04-12
// ---------------------------------------------------------------------------




#include "motorSimple.h"
#include "motor.h"
#include "systemMonitor.h"


/*
 * constructor
 */
MotorSimple::MotorSimple( 
      char * const          name,
      HwPwm * const         hwPwm, 
      DigitalOutput * const phaseOutput, 
      Switch * const        ssrEnable,
      DigitalOutput * const power ) :
   _name(name),
   _hwPwm(hwPwm),
   _phaseOutput(phaseOutput),
   _switch(ssrEnable),
   _pwm(0.0),
   _power(power)
{
  if(_phaseOutput){
    _phaseOutput->state(_phase);
  }


  if( _power){
    _type = ON_OFF;
  }else if(_hwPwm){
    _type = PWM;
  }else if( _switch ){
    _type = SWITCH;
  }else{
    _type = UNKNOWN;
  }
}

MotorSimple::MotorSimple( char * const name, HwPwm * const hwPwm, DigitalOutput * const phaseOutput, Switch * const ssrEnable) :
  MotorSimple::MotorSimple( name, hwPwm, phaseOutput, ssrEnable, NULL){};

MotorSimple::MotorSimple( char * const name, HwPwm * const hwPwm, DigitalOutput * const phaseOutput) :
  MotorSimple::MotorSimple( name, hwPwm, phaseOutput, NULL, NULL){};

MotorSimple::MotorSimple( char * const name, Switch * const ssrEnable ) :
  MotorSimple::MotorSimple( name, NULL, NULL, ssrEnable, NULL){};

MotorSimple::MotorSimple( char * const name, DigitalOutput * const power ):
  MotorSimple::MotorSimple( name, NULL, NULL, NULL, power){};

MotorSimple::MotorSimple(){};


/**
 * Set PWM duty cycle using _hwpwm
 * Speed is actually duty-cycle * 10
 *
 */
Motor::Status MotorSimple::setSpeed(int const speed)
{
  Status retStatus = Success;

  switch(_type){
    case ON_OFF:
      speed > 0 ? _power->on() : _power->off();
      break;
    case PWM:
      if( speed > _maxOnSpeed ){
      _pwm = float(_maxOnSpeed);
      }else if( speed < 0 ){
        _pwm = float(0);
      }else{
        _pwm = float(speed);
      }

      _hwPwm->setDutyCycle(_pwm);

      if ( _doLog ){
        if( _pwm > 0.0 ){
          g_sysMon->printf("%s ON, Speed = %d\r", _name, int(_pwm) );
        }else{
          g_sysMon->printf("%s OFF\r", _name );
        }
      }
      break;
    default:
      retStatus = NotSupported;
      break;
  }
  return retStatus;
}

/**
 * Setting the motor state using _hwpwm
 *
 */
Motor::Status MotorSimple::setState(State state, int const unused)
{

  Status retStatus = Success;
  float dutyCyclePct = 0.0;

  switch(state){
    case On:
    case Init:
    case Forward:
    case Idle:
    case Fast:
    case Slow:
      _state = state;
      dutyCyclePct = _maxOnSpeed;
      g_sysMon->printf("%s ON, Speed = %d\r", _name, int(dutyCyclePct));
      break;
    case Off:
      _state = state;
      dutyCyclePct = 0.0;
      g_sysMon->printf("%s OFF\r", _name );
      break;  
    case Reverse:
    default:
      g_sysMon->printf("%s Unsupported command recieved\r", _name );
      retStatus = NotSupported;
      break;
  }


  if( NotSupported != retStatus ){

    switch(_type){
      case ON_OFF:
        ( dutyCyclePct > 0 ) ? _power->on() : _power->off();
        break;
      case PWM:
        _hwPwm->setDutyCycle(dutyCyclePct);
        break;
      case SWITCH:
        Off != _state ? _switch->on() : _switch->off();
        break;
      default:
        g_sysMon->printf("%s Unsupported motor type \r", _name);
        break;

    }
    _pwm = dutyCyclePct;
  }

  return retStatus;
}
