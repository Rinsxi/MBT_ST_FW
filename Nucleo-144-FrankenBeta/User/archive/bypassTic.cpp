// --------------------------------------------------------------------------
//  bypassTic.cpp
//
//  Description: Drum bypass using Tic Stepper / Pololu controller / driver, header
//
//  Bill Fox, 15 February 2021
//
// --------------------------------------------------------------------------

//!TODO: consider deleting this file since it is no longer uised

#include <stdlib.h>
#include "bypassTic.h"
#include "units.h"

BypassTic::BypassTic(
    char * const              nameStr,
    TIM_HandleTypeDef * const quadDecoderHandle,
    TicStepper * const        stepper,
    HighVoltage * const       highVoltage
    ) :
  QuadDecoder( QuadDecoder::Bypass, quadDecoderHandle, _invert == 1 ),
  Subsystem( nameStr ),
  _stepper(stepper),
  _highVoltage(highVoltage),
  _logLevel(DefaultLogLevel)
{
  counter(0);
  if( stepper ){
    ssPresent( true );
  }
};

BypassTic::BypassTic() :
  BypassTic::BypassTic("None", nullptr, nullptr, nullptr ){};

void
BypassTic::pollTask(){

  switch(_pollState){

    case Off:
    default:
      break;

    case InitStart:

      g_sysMon->printf("%s: Initializing\r", ssName());

      // Turn off the Pololu power
      _delayCount       = 0;
      _pollState        = InitPowerDown;
      _initTries++;

      break;

    case InitPowerDown:
      // redundant to set every time, but reads better
      // Since only a change causes action, fine to just keep updating it
      _requestPowerOff  = true;

      if( _delayCount++ > (1 * 1000 / PollPeriod_ms ) ){
        _pollState        = InitPowerUp;
        _delayCount       = 0;
      }

      break;

    case InitPowerUp:
      // redundant to set every time, but reads better
      // Since only a change causes action, fine to just keep updating it
      _requestPowerOff  = false;
      if( _delayCount++ > (1 * 1000 / PollPeriod_ms ) ){
        _pollState  = InitReset;
      }

      break;

    case InitReset:

      // We need 10ms after reset before configuing
      // so, 50ms poll time means one tick is plenty
      this->deInit();
      _stepper->reset();
      _pollState  = InitResetComplete;

      break;

    case InitResetComplete:

      _pollState = InitGoHomeDir;
      _stepper->init();
      _delayCount = 0;

      break;

    case InitGoHomeDir:
      {
        // step negative the full span plus one full step for margin
        TicStepper::ReturnCode rc {TicStepper::Success};
        rc = _stepper->writeReg32( 
            TicStepper::SetTargetPosition
            , _invert * (- (MicroStepSpan + _stepper->microStepsPerStep()))
            );

        if(rc != TicStepper::Success){
          g_sysMon->printf("%s: _stepper->writeReg32 failed\r", ssName() );
          _pollState = Off; _initTries = 0;
        }else{
        _pollState = InitFindHome;
        }
      }
      break;

    case InitFindHome:

      {
        // Must get here in 10 seconds or we've failed...
        if( _delayCount++ > (10 * 1000 / PollPeriod_ms ) ){
          if( MaxInitTries >= _initTries )
          {
            g_sysMon->printf("%s: Initialize FAILED\r", ssName());
            ssEnable( false );
            _stepper->deInit();
            _pollState = Off; _initTries = 0;

            // Assert the correct Alarm
            switch( _initType )
            {
              case Internal:
                g_sysMon->event( MsgType::AST, EventID::BypassLevel2, SysMonResult::Fail, _hwTargetPosition - _targetPosition  );
                break;

              case PowerUp:
                g_sysMon->event( MsgType::AST, EventID::BypassLevel3, SysMonResult::Fail, _hwTargetPosition - _targetPosition  );
                break;

              default:
                break;
            }
          }
          else
          {
            _pollState = InitStart;
          }

        }else{
          int32_t microPosition {0};
          _stepper->getVariableClearError( TicStepper::CurrentPosition32, microPosition, 4 );
          microPosition *= _invert;
          if( microPosition <= -MicroStepSpan ){
            // set the stepper position
            // When we halt, there is a bit of recoil, so have to set the counter later
            _stepper->writeReg32( TicStepper::HaltAndSetPosition, _invert * ClosedPos );
            _pollState = InitEncoder;
          }
        }
      }
      break;

    case InitEncoder:
      g_sysMon->printf("%s: Initialized\r", ssName());
      counter(ClosedPos);
      _pollState = Off; _initTries = 0;
      ssEnable( true );
      goToPosition(ClosedPos);

      switch( _initType )
      {
        case PowerUp:
          g_sysMon->clearEvent( EventID::BypassLevel2 );
          g_sysMon->clearEvent( EventID::BypassLevel3 );
          g_sysMon->clearEvent( EventID::BypassStuck );
          break;

        case Internal:
        default:
          break;
      }

      break;
  }

  // The following use the pollTask to do work, not part of the state machine

  //
  // Managing the reset timeout is not used as it caused more failures in the Pololu
  //
  _resetTimeout_ms += PollPeriod_ms;
  if( Off != _pollState
      && _resetTimeout_ms >= ResetTimeout_ms
      && Constants::bypassResetCommandTimeoutEnable(Config::id())
    ){
    _resetTimeout_ms = 0;
    _stepper->quick( TicStepper::ResetCommandTimeout );
  }

  //
  // Do the AST once per second
  //
  _ASTtick_ms += PollPeriod_ms;
  if( ssEnable()
      && _ASTtick_ms >= 1000
      ){
    runAST(MsgType::AST);
    _ASTtick_ms = 0;
  }

  //
  // Keep the Pololu controller (and all 24V motors) on unless there is a
  // request from the state machine to turn it off.
  //

  if( _requestPowerOff )
  {
    _stepper->powerEnable( false );
  }
  else
  {
    _stepper->powerEnable( _highVoltage->motorPowerOn() );
  }
}


int
BypassTic::position() {
  if( not ssEnable()
      && Off == _pollState // so we can log initialization data
    )
  { return 777; };

  int32_t microPosition = 0;

  rwErrorCheck( _stepper->getVariableClearError( TicStepper::CurrentPosition32, microPosition, 4 ) );


  return physicalToLogical( _invert * microPosition );
}

int
BypassTic::hwTarget(){
  if( not ssEnable()
      && Off == _pollState // so we can log initialization data
    )
  { return 777; };

  int32_t microPosition = 0;

  rwErrorCheck( _stepper->getVariable( TicStepper::MotorTargetPosition32, microPosition, 4 ) );

  _hwTargetPosition = physicalToLogical( _invert * microPosition );
  return _hwTargetPosition;
}


int
BypassTic::rawDecoder(){

  uint32_t count = counter();

  bool negative = (0x8000 == (count & 0x8000));
  if( negative ){
    return -(int((count ^ 0xffff) + 1));
  }else{
    return int(count);
  }
}

int
BypassTic::decoder(){

  return  (rawDecoder() * OpenPos) / CountSpan;
}

void
BypassTic::goToPosition( int const pos ){
  if( not ssEnable() ){ return; };

  int tempPosition = pos;

  _targetPosition = Units::bound( tempPosition, ClosedPos, OpenPos );

  uint32_t target = logicalToPhysical( _targetPosition );
  _stepper->writeReg32( TicStepper::SetTargetPosition, _invert * target );

  _startStepTime = DelayTimer::time();

  if( not Units::within
      (
        hwTarget()
        , _targetPosition - 2
        , _targetPosition + 2
      )
      && not _debugMode
    )
  {
    g_sysMon->printf("%s: hwTarget() out of bounds\r", ssName() );
    if( ++_consecutiveTgtErrors > 2 ){
      this->init( Internal );
      // g_sysMon->event( MsgType::AST, EventID::Bypass, SysMonResult::Fail, _hwTargetPosition - _targetPosition  );
    }
  }else{
    _consecutiveTgtErrors = 0;
  }

  _targetPosition = Units::bound( pos, ClosedPos, OpenPos ); // restor _targetPosition
}

// private functions

uint16_t
BypassTic::logicalToPhysical( int const logical ){

  return (logical * MicroStepSpan) / OpenPos;
}

int
BypassTic::physicalToLogical( uint16_t physical ){
  return ((physical) * OpenPos) / MicroStepSpan;
}

void
BypassTic::rwErrorCheck( TicStepper::ReturnCode rc){

  switch( rc ){

    case TicStepper::Success:

      _consecutiveRwErrors = 0;
      break;

    case TicStepper::Fail:

      if( ConsecutiveErrorsAllowed == ++_consecutiveRwErrors )
      {
        g_sysMon->printf("%s: %d Consecutive Errors reached\r", ssName(), _consecutiveRwErrors );
        this->init( Internal );
        //g_sysMon->event( MsgType::AST, EventID::Bypass, SysMonResult::Fail, _hwTargetPosition - _targetPosition  );
      }
      break;

    default:
      break;
  }
}

void
BypassTic::runAST(MsgType msgType){

  // The AST tests are all performed in the driver calls above, no need for polled
}

void
BypassTic::init( InitType const initType )
{
  if( ssPresent()
      && not initBusy()
      )
  {
    _pollState = InitStart;
    _initType = initType;
  }
};

void
BypassTic::deInit()
{
  _stepper->deInit();
  this->ssEnable(false);
}

