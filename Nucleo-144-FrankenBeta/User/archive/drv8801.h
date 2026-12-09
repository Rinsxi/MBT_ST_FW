// ---------------------------------------------------------------------------
// drv8801.h
//
// Description: TI DRV8801 half bridge motor driver, header
//
// Created: 2021-02-21
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <atomic>

#include "constants.h"
#include "motor.h"
#include "hwPwm.h"
#include "systemMonitor.h"
#include "units.h"

class DRV8801 : public Motor {
  public:

    DRV8801( char * const, HwPwm * const, DigitalOutput * const phaseOutput );
    ~DRV8801() {};

    //-----------------------------------------------------------------
    // Motor Interface
    //
    Status initialize() { return Success; };
    // Setters
    // Don't like the default speed = 0, but can't change the interface
    Status setState(State const state, int const speed = 0 );
    Status setSpeed(const int);

    Status setState(State const state, bool const log ,int const speed = 0) {return setState(state, speed);};
    Status setSpeed(int const speed, bool const log)  {return setSpeed(speed); };

    Status setAccel(const int time_ms){ _accelTime_ms = time_ms; return Success; };
    Status setDecel(const int time_ms){ _decelTime_ms = time_ms; return Success; };


    // Getters
    State getState() {return _state;};
    char * nameStr() {return _nameStr;};
    //
    //End Motor Interface
    //-----------------------------------------------------------------

    // Driver specific
    //
    // Maximum speed
    Status maxOnSpeed( int const );
    int maxOnSpeed() const { return _maxOnSpeed; };

    // Log Level
    void logLevel(int const val){ _logLevel = val; };
    int logLevel(){ return _logLevel; };

    // Polling
    void pollTask();
    static constexpr int pollPeriod_ms(){ return PollPeriod_ms; };
    //-----------------------------------------------------------------


    static const int  PollPeriod_ms           {50};
    static const int  DefaultAccelTime_ms     {6000};
    static const int  DefaultDecelTime_ms     {PollPeriod_ms};
    static const int  DefaultMaxOnSpeed       {1000};
    static const int  DefaultMinOnSpeed       {50};
    static const int  DefaultOffSpeed         {0};

    constexpr int     pwmChangePerTick( int const accDecTime_ms )
    {
      return ( _maxOnSpeed * pollPeriod_ms() ) / accDecTime_ms;
    };

    static const int  DefaultLogLevel       {3};

  private:

    char * const    _nameStr;
    State           _state;
    int volatile    _pwm;
    int             _newPwm;
    bool volatile   _phase;
    bool            _newPhase;
    int             _maxOnSpeed;
    int             _logLevel;

    HwPwm         *_hwPwm;
    DigitalOutput *_phaseOutput;

    int           _accelTime_ms     {DefaultAccelTime_ms};
    int           _decelTime_ms     {DefaultDecelTime_ms};

    uint32_t      _tick     {0};

};

