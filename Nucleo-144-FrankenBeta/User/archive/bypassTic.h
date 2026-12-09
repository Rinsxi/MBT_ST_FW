// ---------------------------------------------------------------------------
// bypassTic.h
//
// Description: Drum bypass using Tic Stepper / Pololu controller / driver, header
//
// Created: 2021-02-21
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <atomic>
#include <limits>

#include "bypass.h"
#include "units.h"
#include "constants.h"
#include "systemMonitor.h"
#include "subsystem.h"

#include "quadDecoder.h"
#include "ticStepper.h"
#include "hwPwm.h"
#include "highVoltage.h"

class BypassTic: public Bypass, public QuadDecoder, public Subsystem {
  public:

    BypassTic( char * const, TIM_HandleTypeDef * const, TicStepper * const, HighVoltage * const );
    BypassTic();
    ~BypassTic(){};

    char * name() { return ssName(); };
    //
    // Positions are logical and range from 0 to 1000, with 0 being fully
    //    closed and 1000 being fulling open

    void init( InitType const initType );
    void deInit();

    // Getters
    int position();
    int target() {return _targetPosition;};
    int hwTarget();
    int decoder();
    bool debugMode()
    {
      return _debugMode;
    }
    int closedPos(){return ClosedPos;};
    int openPos(){return OpenPos;};
    bool isClosed() {return Units::within( position(), ClosedPos - 5, OpenPos + 5 ); };

    // Subsystem
    bool enabled() {return ssEnable(); };

    // Setters
    void goToPosition( int const );
    void logLevel(int const val){ _logLevel = val; };
    void setDebugMode( bool const val )
    {
      _debugMode = val;
    };

    void v24Power( bool const val )
    {
      _requestPowerOff = not val;
    }



    int const PollPeriod_ms   {50};
    uint32_t  pollPeriod_ms(){ return PollPeriod_ms; };  // 0 turns off polling
    void pollTask();

    static int const ConsecutiveErrorsAllowed {4};
  private:
    TicStepper * const  _stepper;
    HighVoltage * const _highVoltage;

    int const         ResetTimeout_ms {450};

    bool              _debugMode    {false};

    int32_t const     StepSpan      {36};
    int32_t const     MicroStepSpan { StepSpan * _stepper->microStepsPerStep() };
    int32_t const     CountsPerRev  { 8192 };
    int32_t const     CountSpan     { (StepSpan * CountsPerRev) /_stepper->stepsPerRev() };

    static const int  ClosedPos     {0};      // caution, zero is assumed in physical<>logical
    static const int  OpenPos       {1000};
    static const int  MaxTravelTimeMs {10000}; //Max time to travel between open and close in ms
    static const int  AstFailureLimit {50};   //Limit of logical steps for AST failure.

    int32_t _invert {-1};
    uint32_t _deltaLogicalSteps {0};
    uint32_t _startStepTime   {0};

    enum PollState{
      Off                   = 0,
      InitStart             = 1,
      InitPowerDown         = 2,
      InitPowerUp           = 3,
      InitReset             = 4,
      InitResetComplete     = 5,
      InitGoHomeDir         = 6,
      InitFindHome          = 7,
      InitEncoder           = 8,
    };
    volatile PollState
              _pollState        {Off};

    InitType  _initType;


    bool      initBusy()
    {
      return not (Off == _pollState);
    };

    int const DefaultLogLevel   {1};
    int       _logLevel;

    // local functions
    uint16_t  logicalToPhysical ( int const logical );
    int       physicalToLogical( uint16_t physical );

    void      runAST(MsgType msgType);

              // Need to keep this to check that tic board is working
    int       _targetPosition   {0};
    int       _hwTargetPosition{0};

    int       _delayCount       {0};

    int       _resetTimeout_ms  {ResetTimeout_ms};  // do reset timeout first poll

    int       _ASTtick_ms       {0};

    int       _consecutiveRwErrors{0};
    int       _consecutiveTgtErrors{0};
    void      rwErrorCheck( TicStepper::ReturnCode );

    bool      _requestPowerOff  {false};

    int const _failPos          {800};

    // Reinitialize attempts
    size_t const
              MaxInitTries      {2};  // Retry only once
    size_t    _initTries        {0};

    int rawDecoder();

};
