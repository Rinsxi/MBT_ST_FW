// ---------------------------------------------------------------------------
// bypassEvt.h
//
// Description: Drum bypass, EVT bang-bang version, header
//
// Created: 2023-04-05
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <atomic>
#include <limits>

#include "bypass.h" // Abstract interface class
#include "systemMonitor.h"
#include "digitalOutput.h"


class BypassEvt : public Bypass {
  public:

    BypassEvt(
      char * const    name,
      DigitalOutput * bypassOpen
    );

    BypassEvt();

    virtual ~BypassEvt() = default;

    char * name() { return _name ? _name : const_cast<char*>("NoName"); };
    //
    // Positions are logical and range from 0 to 1000, with 0 being fully
    //    closed and 1000 being fulling open

    uint32_t  pollPeriod_ms() { return PollPeriod_ms; };
    void pollTask() {return; };

    void init( InitType const initType ) {return; };
    void deInit() {return; };

    // Getters
    int position() {return _position; };
    int target() {return _target; };
    int hwTarget() {return _target; };
    int decoder() {return _target; };
    bool debugMode() {return false; };
    int closedPos() {return ClosedPos; };
    int openPos() {return OpenPos; };
    bool isClosed() {return Units::within( _position, ClosedPos - 5, ClosedPos + 5 ); };

    // Subsystem
    bool enabled() {return true; };

    void goToPosition( int const );
    void logLevel(int const val);
    void setDebugMode( bool const val ) {return; };

    void v24Power( bool const val ) {return; };

    // run motor and doneMoving are implemented to satisfy parent class definition
    // they are not used here
    bool runMotor(){ return false;};
    bool doneMoving(){ return true;};
  private:

    char * const      _name             {nullptr};
    int               _target           {0};
    int               _position         {0};
    uint32_t const    PollPeriod_ms     {0};  // 0 indicates no poll
    DigitalOutput *   _closeBypass      {nullptr};

    int               _logLevel         {0};

    static int const         ClosedPos         {0};
    static int const         OpenPos           {1000};
    static_assert( OpenPos > ClosedPos, "BypassEvt: Open Positions must be greater than closed position" );

};
