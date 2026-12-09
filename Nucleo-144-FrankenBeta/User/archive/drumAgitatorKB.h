// ---------------------------------------------------------------------------
// drumAgitatorKB.h
//
// Description: Drum agitator based on KB motion controller 
//
// Created: 2018-09-18
// ---------------------------------------------------------------------------

#pragma once

#include "constants.h"
#include "drumAgitatorKB.h"
#include "drumAgitatorVFD.h"
#include "motor.h"

#include "hwPwm.h"
#include "switch.h"

class DrumAgitatorKB : public Motor {
  public:

    DrumAgitatorKB( Constants::DRUM_AGITATOR_CTLS, HwPwm*, Switch* fwd, Switch* rev ); // With fwd & rev enables
    DrumAgitatorKB( Constants::DRUM_AGITATOR_CTLS, HwPwm*, Switch* );                  // With single enable
    ~DrumAgitatorKB() {};

// This 'API' is informally shared with VFD, change in both places.

    Status initialize() { return Success; };
    //Setters
    Status setState(const State state, const int speed = 0);
    Status setDirection(const State state);
    Status setSpeed(const int speed);

    Status setState(const State state, const bool log ,const int speed = 0) {return setState(state, speed);};
    Status setDirection(const State state, const bool log) {return setDirection(state);};
    Status setSpeed(const int speed, const bool log)  {return setSpeed(speed); };


    //Getters
    float getPwm() {return _pwm;};

    char * name() {return "KB Agitator";}
    void pollTask();

  private:

    volatile int _seqState;

    Constants::DRUM_AGITATOR_CTLS _type;
    float _pwm;
    HwPwm *_hwPwm;
    Switch *_switch;
    Switch *_switchFwd;
    Switch *_switchRev;

    void _updatePWM( const int speed );
    void _v2enable(const bool enb);
    void _v3enable(Switch *sw, const bool enb);

    char * const _logHeader = "Drum Agitator ";
};

