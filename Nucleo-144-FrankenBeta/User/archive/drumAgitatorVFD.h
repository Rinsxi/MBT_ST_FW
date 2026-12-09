// ---------------------------------------------------------------------------
// drumAgitatorVFD.h
//
// Description: Drum agitator using VFD
//
// Created: 2018-09-18
// ---------------------------------------------------------------------------

#pragma once

#include "constants.h"
#include "mbComms.h"
#include "motor.h"
#include "systemMonitor.h"

class DrumAgitatorVFD : public Motor{
  public:

    DrumAgitatorVFD( mbComms *);
    ~DrumAgitatorVFD() {};

    Status initialize() {return Success;};
    //Setters
    Status setState(const State state, const int speed = 0);
    Status setDirection(const State state);
    Status setSpeed(const int speed);

    Status setState(const State state, bool const log ,const int speed = 0) {return setState(state, speed);};
    Status setDirection(const State state, const bool log) {return setDirection(state);};
    Status setSpeed(const int speed, bool const log)  {return setSpeed(speed); };


    //Getters
    State getState() {return _state;};
    int getSpeed() {return _speed;};

    char * name() {return "VFD Agitator";}
    Status runBist(State direction, int speed, char *errorMsgBuffer, int bufferLen);

    //Getters
    bool getCurrent(float &current)  { return _mbus->getCurrent( ModbusVFD::DRUM_AGITATOR, current);};
    bool getRPM(float &rpm)          { return _mbus->getRPM( ModbusVFD::DRUM_AGITATOR, rpm );};

    void pollTask();

  private:

    Motor::Status runAST(MsgType msgType, char *errorMsgBuffer = NULL, int bufferLen = 0);

    mbComms * _mbus;

    const uint32_t _steadyStateTime = (12*1000*1000);  //Max time in us for motor gets to steaddy-state speed and registers are read.

    char * const _logHeader = "Drum Agitator VFD";
    
    static const int DRUM_MAXSPEED = 600;
 };

