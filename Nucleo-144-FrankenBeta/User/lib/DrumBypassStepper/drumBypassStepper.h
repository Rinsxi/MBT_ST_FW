// ---------------------------------------------------------------------------
// drumBypassStepper.h
//
// Description: Drum heater bypass motor control object created for SR1 
//
//
// carries a lot of baggage from previous implementation of bypass object 
// TODO: standardize interface with all stepper gate type objects and deprecate this class
//
// Author: Pierre V. Baudin
// Created: 2024-02-08
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <atomic>
#include <limits>

#include "bypass.h" // Abstract interface class
#include "systemMonitor.h"
#include "StepperGate.h"
// #include "digitalOutput.h"


class DrumBypassStepper : public Bypass {
  public:

    DrumBypassStepper(
      char * const    name,
      HeaterBypassStepperGate * gate_controller
    );

    DrumBypassStepper();

    virtual ~DrumBypassStepper() = default;

    char * name() { return _name ? _name : const_cast<char*>("NoName"); };
    //
    // Positions are logical and range from 0 to 1000, with 0 being fully
    //    closed and 1000 being fulling open

    uint32_t  pollPeriod_ms() { return PollPeriod_ms; };
    void pollTask() {return; };

    void init( InitType const initType ) {
      if(_gate_controller){ _gate_controller->execOK(HeaterBypassStepperGate::INIT); }
      return;
    };
    void deInit() {return; };

    // Getters
    int   position()   {return  _position; };
    int   target()     {return  _target;   };
    int   hwTarget()   {return  _target;   };
    int   decoder()    {return  _target;   };
    bool  debugMode()  {return  false;     };
    int   closedPos()  {return  ClosedPos; };
    int   openPos()    {return  OpenPos;   };
    bool  isClosed()   {return  Units::within( _position, ClosedPos - 5, ClosedPos + 5 );};

    // Subsystem
    bool enabled() {return true; };

    void goToPosition( int const );
    void logLevel(int const val);
    void setDebugMode( bool const val ) {return; };

    void v24Power( bool const val ) {return; };

    bool runMotor(){
      //must call every iteration of main loop for responsive speed and acceleration control
      if (_gate_controller){
        return _gate_controller->runMotor();
      } 
      else return false;
    };

    bool doneMoving(){
      if (_gate_controller){
        return _gate_controller->doneMoving();
      } 
      else return true;
    };

  private:
    HeaterBypassStepperGate* _gate_controller {nullptr};

    char * const      _name             {nullptr};
    int               _target           {0};
    int               _position         {0};
    uint32_t const    PollPeriod_ms     {0};  // 0 indicates no poll
    // DigitalOutput *   _closeBypass      {nullptr};

    int               _logLevel         {0};

    static int const         ClosedPos         {1000};
    static int const         TriggerPos        {500};
    static int const         OpenPos           {0};
    static_assert( ClosedPos > OpenPos, "DrumBypassStepper: Open Positions must be greater than closed position" );

};
