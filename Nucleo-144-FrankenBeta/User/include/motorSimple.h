// ---------------------------------------------------------------------------
// motorSimple.h
//
// Description: Simple Derived Motor class, supporting control such as on/off 
//              or PWM
//
// Created: 2021-01-18, renamed from coolerAgitator on 2023-04-12
// ---------------------------------------------------------------------------

#pragma once

#include "constants.h"
#include "motor.h"
#include "switch.h"

#include "hwPwm.h"

class MotorSimple : public Motor {
  public:

    enum Type {
      ON_OFF,
      SWITCH,
      PWM,
      UNKNOWN,
    };

    MotorSimple( char * const name, HwPwm * const, DigitalOutput * const phaseOutput, Switch * const ssrEnable, DigitalOutput * const power);
    MotorSimple( char * const name, HwPwm * const, DigitalOutput * const phaseOutput, Switch * const ssrEnable);
    MotorSimple( char * const name, HwPwm * const, DigitalOutput * const phaseOutput );
    MotorSimple( char * const name, Switch * const ssrEnable );
    MotorSimple( char * const name, DigitalOutput * const );
    MotorSimple();
    ~MotorSimple() {};

    virtual Status initialize() { return Success; };
    //Setters
    virtual Status setState(const State state, const int speed = 0 );
    virtual Status setSpeed(const int speed);

    virtual Status setState(const State state, const bool log , const int speed = 0) {return setState(state, speed);};
    virtual Status setSpeed(const int speed, const bool log)  {return setSpeed(speed); };


    char * name() {return _name;};


  protected:
    volatile float  _pwm        { 0 };
    int const       _maxOnSpeed { Constants::motorSimpleMaxOnSpeed(Config::id()) };
    const bool      _phase      { false };

    HwPwm         *_hwPwm       {nullptr};
    Switch        *_switch      {nullptr};
    DigitalOutput *_phaseOutput {nullptr};
    DigitalOutput *_power       {nullptr};
    Type          _type         {UNKNOWN};
    char *        _name         {"Undefined MotorSimple"};


};

