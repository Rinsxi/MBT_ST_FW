// ---------------------------------------------------------------------------
// motor.h
//
// Description: Interface class for all motors
//
// Created: 2020-11-24
// ---------------------------------------------------------------------------

#pragma once

#include "constants.h"

class Motor {

  public:
    enum State{
      Init,
      Off,
      On,
      Reverse,
      Forward,
      Idle,
      Fast,
      FlowReversal,
      Slow,
      Slower
    };

    enum Status{
       Success = 0,
       NotSupported,
       Busy,
       WrongState,
       SelfTestPending,
       UnknownError,
       SystemError,
    };

    Motor() {};
    ~Motor() {};

    virtual Status            initialize() { return NotSupported; } ;
    virtual Status            setState(const State state, const int speed = 0 ) { return NotSupported; };
    virtual Status            setDirection( const State direction) { return NotSupported; };
    virtual Status            setSpeed(const int speed) { return NotSupported; };

    virtual Status            setState(const State state, const bool log, const int speed = 0) { return NotSupported; };
    virtual Status            setDirection( const State direction, const bool log) { return NotSupported; };
    virtual Status            setSpeed(const int speed, const bool log) { return NotSupported; };

    virtual void              pollTask( void ) {};
    virtual void              selfTest() {};
    //virtual int               pollPeriod_ms( void ) { return 1000; };
    virtual char *            name( void ) {return "";};
    virtual void              setMaxSpeed( int const val ) {};
    virtual bool              getDirection( int &dir ) { return false; };
    virtual bool              getCurrent( float &current ) { return false; };
    virtual bool              getRPM( float &rpm ) { return false; };
    virtual bool              getFreqFromRPM( int &freq ) { return false; };
    virtual int               getDecel( ) { return 0; };
    virtual int               getAccel( ) { return 0; };
    virtual bool              isMotorHealthy() { return false; };

    virtual int               getFastPwm(){ return 1000; };
    virtual int               getFlowReversalCompPwm(){ return 0; };

    virtual Status            maxOnSpeed( int const ){return Success; };
    virtual int               maxOnSpeed() const    { return 1000; };

    virtual Status            setAccel( int const time_ms ){return NotSupported; };
    virtual Status            setDecel( int const time_ms ){return NotSupported; };
    virtual void              ISR(){return;};

    virtual Status            runBist(State direction, int speed, char *errorMsgBuffer, int bufferLen){return NotSupported; };

    void                      SetdoLog( bool doLog ){ _doLog = doLog; };

    virtual int               getSetSpeed()    { return _speed; };
    State                     getSetState()    { return _state;};
    State                     getSetDirection(){ return _direction; };

    Status                    reverseDirection(){ 
                                if( _direction == Forward ){
                                  return setDirection(State::Reverse);
                                }
                                return setDirection(State::Forward);
                              }

    char const * _stateStr(State const state){
      switch (state){
        case      Init:          return      "INIT";
        case      Off:           return      "OFF";
        case      On:            return      "ON";
        case      Reverse:       return      "REVERSE";
        case      Forward:       return      "FORWARD";
        case      Idle:          return      "IDLE";
        case      Fast:          return      "FAST";
        case      FlowReversal:  return      "FlOW_REV_C";
        case      Slow:          return      "SLOW";
        default:                 return      "unknown";
      };
    }
protected:
    bool _doLog = true;
    State     _state = Off;
    State     _direction = Forward;
    int       _speed = 0;
    uint32_t _motorStartTime = 0;
    bool     _bistRunning = false;
    int      _maxPWM = 0;
};

