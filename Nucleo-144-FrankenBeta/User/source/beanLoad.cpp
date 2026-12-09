#include "beanLoad.h"
#include "StepperGate.h"
#include "systemMonitor.h"
#include "delayTimer.h"

BeanLoad::BeanLoad(
    TYPE const            type, 
    Switch * const        permanentElectromagnet,  
    DigitalOutput * const openMain,
    Opto * const          hopperPresent, 
    bool const            hopperPresentState, 
    Opto * const          openSensor,
    Opto * const          closedSensor
  ) :
  _type(type),
  _permanentElectromagnet(permanentElectromagnet),
  _openMain(openMain),
  _hopperPresent(hopperPresent),
  _hopperPresentState(hopperPresentState),
  _openSensor(openSensor),
  _closedSensor(closedSensor),
  _closeTick(_maxTicks),
  _openTick(-1),
  _valveNameStr( V4_PNEUMATIC == type ? "Butterfly" : "Main")
{
  _actionMaxTime = _beanLoadActionMaxTime;
};

BeanLoad::BeanLoad(
      TYPE const            type,
      DigitalOutput * const openMain
    ) : BeanLoad::BeanLoad
        (
         type,
         nullptr,
         openMain,
         nullptr,
         false,
         nullptr,
         nullptr
        ) {};

BeanLoad::BeanLoad( TYPE const  type ) :
  BeanLoad::BeanLoad ( type, nullptr )
{};

BeanLoad::~BeanLoad() {}

bool
BeanLoad::execOK(const BeanGate::COMMAND command){
  bool retv = false;
  switch (_type){
    case V7_SR1_MAIN_BOARD_STEPPER:
      switch(command){
        case INIT:
          retv = _beanLoadStepperGate->execOK(BeanLoadStepperGate::INIT);
          break;
        case OPEN:
          beansConfirmedInHopper(false);
          retv = _beanLoadStepperGate->execOK(BeanLoadStepperGate::OPEN);
          break;
        case CLOSE:
          retv = _beanLoadStepperGate->execOK(BeanLoadStepperGate::CLOSE);
          break;
        case CLOSE_UNCONDITIONAL:
          retv = _beanLoadStepperGate->execOK(BeanLoadStepperGate::CLOSE_UNCONDITIONAL);
          break;
        case STOP:
          retv = _beanLoadStepperGate->execOK(BeanLoadStepperGate::STOP);
          break;
        default:
          retv = false;
          break;
      }
      break;

    case V5_PNEUMATIC_R:
    case V6_PYRA_STEPPER:
      switch(command){
        case OPEN:
          if( V5_PNEUMATIC_R == _type )
          {
            _openTick = 0;  // Let the state machine do the work;
            initAST(Open);
          }
          if( V6_PYRA_STEPPER == _type )
          {
            if(_openMain)
            {
              _openMain->on();
            }
            _setToOpen  = true;
          }
          retv = true;
          break;

        case CLOSE:
        case CLOSE_UNCONDITIONAL:
          // DVT-119 Prefer to close Main even when no hopper
          if(_openMain){

            _openMain->off();
            _setToOpen  = false;

            if( V6_PYRA_STEPPER != _type )
            {
              initAST(Closed);
            }

            retv = true;
          }else{
            retv = false;
          }
          break;

        case INIT:
        case STOP:
          retv = true;
          break;
        default:
          retv = false;
          break;
      }
      break;
    default:
      break;
  }
  if(retv){
    // Only log if command issued
    switch(command){
      case INIT:
        g_sysMon->printf("Bean Load Init\r");
        break;
      case OPEN:
        g_sysMon->printf("Bean Load Open\r");
        // Pulse the shop roaster bean-load trigger (PC4) low; released
        // in pollTask() after a minimum of 1s
        _beanLoadTriggerPin->off();
        _beanLoadTriggerPulseStartTime = DelayTimer::time();
        _beanLoadTriggerPulseActive    = true;
        break;
      case CLOSE_UNCONDITIONAL:
        g_sysMon->printf("Bean Load Close Unconditional\r");
        break;
      case CLOSE:
        g_sysMon->printf("Bean Load Close\r");
        break;
      case STOP:
        g_sysMon->printf("Bean Load Stop\r");
        break;
      default:
        break;
    }
  }
  return retv;
}

bool BeanLoad::hopperPresent(){
  return rawHopperPresent() || _lastKnownPresenceState;
}

bool BeanLoad::rawHopperPresent(){
  return
    Config::pyra()    // Test for pyra() _before_ so we don't use _hopperPresent
                      // when it is set to nullptr
    || ( _hopperPresent != nullptr && (_hopperPresent->state() == DigitalInput::HIGH) == _hopperPresentState );
}

BeanGate::Status
BeanLoad::status(){
  switch(_type){
    case V5_PNEUMATIC_R:
      if( Constants::beanLoadFakeClosed(Config::id()) )
      {
        if( _v4openAsserted() )
        {
          return BeanGate::Open;
        }else
        {
          return BeanGate::Closed;
        }
      }else
      {
        if (Constants::beanLoadNoOpenSensor(Config::id())) {
          // RFW-328 use only close sensor, infer open if not closed
          return _v4closeAsserted()
            ? BeanGate::Closed : BeanGate::Open;
        } else {
          if( !_v4openAsserted() && !_v4closeAsserted() ){
            return BeanGate::Unknown;
          }else if( _v4openAsserted() && !_v4closeAsserted()){
            return BeanGate::Open;
          }else if( !_v4openAsserted() && _v4closeAsserted()){
            return BeanGate::Closed;
          }else{
            return BeanGate::Both;
          }
        }
      }
    case V6_PYRA_STEPPER:
      return _setToOpen ? BeanGate::Open : BeanGate::Closed;

    case V7_SR1_MAIN_BOARD_STEPPER:
      return _beanLoadStepperGate->opening() ? BeanGate::Open : BeanGate::Closed;

    default:
      return BeanGate::Unknown;
  }
}
      

char
BeanLoad::statusChar(){
  return BeanGate::gateStatusChar( this->status() );
}

void
BeanLoad::checkCloseInit(const uint16_t tick){
  _closeTick  = tick;
  _closeTries = 0;
}

void
BeanLoad::checkClose(const uint16_t tick){
  switch(tick - _closeTick){
    case _closeDurationTicks:
      if( BeanGate::Closed == this->status() ){
        _closeTick = _maxTicks; // We're done, don't do anything more
      }else{
        // Didn't go close, now open it
        this->execOK(OPEN);
      }
      break;
    case _closeDurationTicks + _openDurationTicks:
      this->execOK(CLOSE_UNCONDITIONAL);
      break;
    case _closeDurationTicks * 2 + _openDurationTicks:
      _closeTries++;
      if( BeanGate::Closed == this->status()){
        _closeTick = _maxTicks;  // All done!
      } else if(_closeTries < _maxCloseTries){
        _closeTick = tick + _closeDurationTicks - 1;  // Try again!
      }else{
        _closeTick = _maxTicks; // That's all we'll do
      }
      break;
    default:
      break;
  }
}

void
BeanLoad::pollTask(){
  if( not hopperPresent() 
    || ( BeanGate::Open == this->status())  ){
    _beansConfirmedInHopper = false;
  }
  if( _openTick >= 0 )
  {
    switch(_openTick++){
      case 0:
        if(_openMain){
          _openMain->on();
        }
        break;
      case _v4startDelay:
        if( BeanGate::Open == this->status() ){
          if(_permanentElectromagnet){
            _lastKnownPresenceState = true;
            _permanentElectromagnet->on();
            g_sysMon->printf("Bean Load Open, Flap Opened\r");
          }
        }else{
          g_sysMon->printf("Bean Load Open, %s Valve Failed\r", _valveNameStr);
        }
        break;
      case _v4startDelay + _v4magnetOnTime:
        if(_permanentElectromagnet){
          _permanentElectromagnet->off();
        }
        _lastKnownPresenceState = false;
        break;
      case _v4startDelay + _v4magnetOnTime + _v4closeDelay:
        _openTick = -1; // stop the state machine...
        break;
      default:
        break;
    }
  }

  // Release the shop roaster bean-load trigger (PC4) once at least
  // one full second has elapsed since it was pulled low. Using
  // elapsed time (not just "next pollTask call") guarantees a
  // minimum 1s pulse even if OPEN was issued right before this tick.
  if( _beanLoadTriggerPulseActive
      && (DelayTimer::time() - _beanLoadTriggerPulseStartTime) >= (1000 * DelayTimer::One_msec()) )
  {
    _beanLoadTriggerPin->on();
    _beanLoadTriggerPulseActive = false;
  }

  runAST();

}

//---------------------------------------------
//run AST
//AST events doesn't gets enabled until after POST

void BeanLoad::runAST( )
{
  uint32_t nowTime;
  bool fail;

  nowTime = DelayTimer::time();
  if ( _bistRunning              ||
      (_desiredState == Unknown) ||
      ((nowTime - _actionStartTime ) < _actionMaxTime) )
  {
    return;
  }

  BeanGate::Status expectedStatus = (_desiredState == Open) ? BeanGate::Open : BeanGate::Closed;
  BeanGate::Status actualStatus = status();

  fail = expectedStatus != actualStatus;
  g_sysMon->event( MsgType::AST, EventID::BeanLoad, fail, actualStatus );
}

//---------------------------------------------
//Start a selftest open/close action.
//This function gets called periodically and it needs to complete before timeout.

BeanGate::SelfTestStatus BeanLoad::runBIST( Status stCmd, char *msgBuffer, int bufferLen )
{
  uint32_t nowTime = DelayTimer::time();
  SelfTestStatus teststatus = SelfTestPending;
  COMMAND command = (stCmd == Open) ? BeanLoad::OPEN : BeanLoad::CLOSE;
  BeanGate::Status expectedStatus = (command == OPEN) ? BeanGate::Open : BeanGate::Closed;
  BeanGate::Status startingStatus = (command == OPEN) ? BeanGate::Closed : BeanGate::Open;
  BeanGate::Status actualStatus = status();

  //Start open/close action if it is not already started
  if( not _bistRunning )
  {

    if( actualStatus != startingStatus )
    {
      snprintf(msgBuffer, bufferLen, "Bad state.Cmd=%u st=%u", command, actualStatus);
      teststatus = ErrorState;
    }
    else
    {
      _bistRunning = true;

      g_sysMon->printf(MsgType::BIST, "BeanLoad test: %s\r", (command == OPEN) ? "Open" : "Close" );

      //Start the action, _actionStartTime will be set in exec()
      execOK(command);
      teststatus = SelfTestPending;
    }
    return teststatus;
  }

  if( actualStatus == expectedStatus )
  {
    teststatus = Success;
    snprintf(msgBuffer, bufferLen , "BeanLoad state=%u", expectedStatus );
  }
  else if ( (nowTime - _actionStartTime ) > _actionMaxTime )
  {
    snprintf(msgBuffer, bufferLen , "%s Failed.[%u %u]",
                              (command == OPEN) ? "Open" : "Close", expectedStatus, actualStatus);
    teststatus = (command == OPEN) ? ErrorOpen : ErrorClose;
  }

  if( teststatus != SelfTestPending)
  {
    _bistRunning = false;
  }

  return teststatus;

}
