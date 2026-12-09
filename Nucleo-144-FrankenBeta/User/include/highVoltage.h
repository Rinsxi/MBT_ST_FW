// --------------------------------------------------------------------------
//  highVoltage.h
//
//  Description: High Voltage Power management, safety monitor, header
//
//  Bill Fox, 21 January 2021
//
// --------------------------------------------------------------------------
#pragma once
#include <cstddef>
#include <cstdint>
#include <atomic>

#include "interlock.h"
#include "digitalOutput.h"
#include "opto.h"
#include "delayTimer.h"

// Managment of the high voltage power, i.e. control of the 208/220VAC for motors and heaters

class HighVoltage{
  public:

    enum Type {
      NoControl,
      AIO,          // Minimal control start at A I/O rev E, only MotorPower -> Standby
      ControlBoard, // Control board can control Standby <-> MotorPower transitions
      ControlBoardRevDBplus,
      SR1_MainBoard,
      NumTypes,
    };


    enum State {
      Standby,
      MotorPowerPossible,
      MotorPower,
      NumStates,
    };

    // Full Constructor, use this for Control Board D plus, ctlBdDplus()
    HighVoltage( Type const, Interlock *, Opto *active, DigitalOutput *holdFFd, DigitalOutput *momentaryClk, Opto *momentaryIn );

    // Use this constructor for Control Board B ctlBdB()
    HighVoltage( Type const, Interlock *, Opto *active, DigitalOutput *holdFFd );
    // Use this constructor if active status available
    HighVoltage( Type const, Interlock *, Opto *active );
    // Use the no parameter constructor for pre v.1.3 that is always MotorPower
    HighVoltage( Type const );

    // Getter(s)
    Type type() const {return _type;};
    State state();
    char *stateStr(State state) const{
      switch( state ){
        default:
        case Standby:             return "Standby";
        case MotorPowerPossible:  return "Motor Power Possible";
        case MotorPower:          return "Motor Power";
      }
    }

    bool heaterRelayStatus();
    bool motorPowerOn()
    {
      /* motors are now always on */
      return true;
    }

    // Setter(s)
    // v2 can set to Standby or MotorPower:
    // v1.3 can only saet to Standby
    // pre v1.3 has no control of HighVoltage state
    void state( State const );

    /*
        Heater Power Enable request is succesful if sequence is started 
        and is the correct request, this does not indicate that the 
        heater is on yet.
     */
    bool heaterPowerEnable(const bool on);

    /*
        isInterlockBroken returns true if any interlock is broken, 
        meaning one of the interlock inputs is reporting not closed.    
    */
    bool isInterlockBroken(void);

    /*
        performingStateChangeSequence returns true if we are in the middle 
        of a state change sequence, this is used to prevent multiple requests
     */
    bool performingStateChangeSequence(void);

    // to debounce the noisey active on v1.3
    void pollTask();

    // Pull PC5 low for at least 1s. Idle is high; pollTask() releases it.
    void pulsePreheatTrigger();

    /*
    *  IMPORTANT NOTE: The datasheet for the AZ2705 states that the
    *  the maxium Operate Time for this relay is 30ms. This means that we 
    *  need the minimum on time for our momentary clock
    *  is also 30ms. This is because the CLR signal of our Flip FLop is directly
    *  connected to feedback from the relay coil, so the coil must be energized and
    *  propagate all the way through the relay to our flip flop to ensure latching the
    *  flip flop is succesful. This means then that our poll period must be 30ms or greater.
    */
    static const uint32_t _pollPeriodUs {DelayTimer::millisecondsToMicroseconds(100)};
  private:

    void motorPower( bool const );

    bool isActive()
    {
      if( _active )
      {
        return _active->logic();
      }
      else
      {
        return true;
      }
    }

    // Constants
    static const unsigned int SequenceStart {1};

    // Class variables
    Type          _type;
    Interlock     *_interlock;
    DigitalOutput *_holdFFd, *_momentaryClk;
    Opto          *_active, *_momentaryIn;
    bool          _goToOn                   {false};

    // Shop roaster preheat trigger (PC5): driven high from reset
    // (BeanLoadTriggerHoldHigh) and held high here. Pulled low for at
    // least 1s when preheat is entered. Released in pollTask().
    DigitalOutput *_preheatTrigger {new DigitalOutput(GPIO::PC5, true, true)};
    bool           _preheatTriggerPulseActive {false};
    uint32_t       _preheatTriggerPulseStartTime {0};

    // pollTask()
    bool          _activeResult, _activePrevious;
    unsigned int  _activeCount;
    int           _sequenceCounter          {0};
    State         _lastState;
};
