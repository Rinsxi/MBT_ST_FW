// ---------------------------------------------------------------------------
// bypass.h
//
// Description: Drum bypass, Abstract class, header
//
// Created: 2023-04-03
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <atomic>
#include <limits>


class Bypass  {
  public:

    enum InitType
    {
      Internal,   // This is to mitigate level 1, if fails we assert level 2
      PowerUp,    // A failure in this is not repairable and needs CX/TS alert
      KioskMonitor,
    };

    virtual ~Bypass() = default;

    virtual char * name() = 0;
    //
    // Positions are logical and range from 0 to 1000, with 0 being fully
    //    closed and 1000 being fulling open

    virtual uint32_t  pollPeriod_ms() = 0;
    virtual void pollTask() = 0;
   
    //runMotor needed for flexystpper based control
    virtual bool runMotor() = 0;
    virtual bool doneMoving() = 0;

    virtual void init( InitType const initType ) = 0;
    virtual void deInit() = 0;

    // Getters
    virtual int position() = 0;
    virtual int target() = 0;
    virtual int hwTarget() = 0;
    virtual int decoder() = 0;
    virtual bool debugMode() = 0;
    virtual int closedPos() = 0;
    virtual int openPos() = 0;
    virtual bool isClosed() = 0;

    // Subsystem
    virtual bool enabled() = 0;

    virtual void goToPosition( int const ) = 0;
    virtual void logLevel(int const val) = 0;
    virtual void setDebugMode( bool const val ) = 0;

    virtual void v24Power( bool const val ) = 0;

};
