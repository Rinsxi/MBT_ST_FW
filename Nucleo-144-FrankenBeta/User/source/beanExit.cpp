#include "beanExit.h"
#include "systemMonitor.h"

BeanExit::BeanExit(TYPE const type,
    DigitalOutput * const open,
    DigitalOutput * const close,
    Opto         * const notSensor1,
    Opto         * const notSensor2
    ) :
  _type(type),
  _close(close),
  _open(open),
  _notSensor1(notSensor1),
  _notSensor2(notSensor2),
  _enable(true)
{
  _actionMaxTime = _beanExitActionMaxTime;
};


void BeanExit::exec(const COMMAND command){
  if(!_enable) {
    return;
  }
  switch (_type){

    case V9_PNEUMATIC_R:
    case V10_PNEUMATIC_R:
      switch(command){
        case OPEN:
          if(_open){
            _open->on();
          }
          if(_close){
            _close->off();
          }
          initAST(Open);
          break;
        case INIT:
        case CLOSE:
          if(_open){
            _open->off();
          }
          if(_close){
            _close->on();
          }
          initAST(Closed);
          break;
        case HOME:
        case STOP:
        default:
          break;
      }
      break;
    case NO_EXIT:
      _desiredState = getStatusFromCommand(command);
      break;
    default:
      break;
  }
  // Do the logging
  if( NO_EXIT != _type){
    switch(command){
      case INIT:
        g_sysMon->printf("Bean Exit Init\r");
        break;
      case OPEN:
        g_sysMon->printf("Bean Exit Open\r");
        break;
      case HOME:
        g_sysMon->printf("Bean Exit Home\r");
        break;
      case CLOSE:
        g_sysMon->printf("Bean Exit Close\r");
        break;
      case STOP:
        g_sysMon->printf("Bean Exit Stop\r");
        break;
      case RESET:
        g_sysMon->printf("Bean Exit Reset\r");
        break;
      default:
        break;
    }
  }
}


BeanGate::Status
BeanExit::status(){
  BeanGate::Status status = BeanGate::Status::Unknown;

  switch (_type){
    case V9_PNEUMATIC_R:
      if(  this->_isOpen() && !this->_isClosed() ){
        status = Open;
      }else if( !this->_isOpen() &&  this->_isClosed() ){
        status = Closed;
      }else if( !this->_isOpen() &&  !this->_isClosed() ){
        status = Open; // Can't have unknown for open!!!
      }else if(  this->_isOpen() &&  this->_isClosed() ){
        status = Both;
      }

      break;

    case V10_PNEUMATIC_R:

      //Only or Open, RFW-359
      if(this->_isClosed()){
        status = Closed;
      }else{
        status = Open;
      }
      break;
    case NO_EXIT:
      status = _desiredState;
      break;
    default:
      status = Closed;
      break;
  }
  return status;
}

char
BeanExit::statusChar(){
  return BeanGate::gateStatusChar(this->status());
}

void
BeanExit::enable(bool const enb){
  _enable = enb;
}

//---------------------------------------------
void BeanExit::pollTask( )
{ 
  if(NO_EXIT != _type)
  {
    runAST();
  }
}

//---------------------------------------------
//run AST
//AST events doesn't gets enabled until after POST

void BeanExit::runAST( )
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

  BeanGate::Status expectedStatus = (_desiredState == Open) ? Open : Closed;
  BeanGate::Status actualStatus = status();

  fail = expectedStatus != actualStatus;
  g_sysMon->event( MsgType::AST, EventID::BeanExit, fail, actualStatus );
}

//---------------------------------------------
//Start a selftest open/close action.
//This function gets called periodically and it needs to complete before timeout.

BeanGate::SelfTestStatus BeanExit::runBIST( Status stCmd, char *msgBuffer, int bufferLen )
{
  uint32_t nowTime = DelayTimer::time();
  SelfTestStatus testStatus = SelfTestPending;
  COMMAND command = (stCmd == Open) ? BeanExit::OPEN : BeanExit::CLOSE;
  BeanGate::Status expectedStatus = (command == OPEN) ? Open : Closed;
  BeanGate::Status startingStatus = (command == OPEN) ? Closed : Open;
  BeanGate::Status actualStatus = status();

  //Start open/close action if it is not already started
  if( not _bistRunning )
  {

    if( actualStatus != startingStatus )
    {
      snprintf(msgBuffer, bufferLen, "Bad state.Cmd=%u st=%u", command, actualStatus);
      testStatus = ErrorState;
    }
    else
    {
      _bistRunning = true;

      g_sysMon->printf(MsgType::BIST, "BeanExit test: %s\r", (command == OPEN) ? "Open" : "Close" );

      //Start the action, _actionStartTime will be set in exec()
      exec(command);
      testStatus = SelfTestPending;
    }
    return testStatus;
  }

  if( actualStatus == expectedStatus )
  {
    testStatus = Success;
    snprintf(msgBuffer, bufferLen , "BeanExit state=%u", expectedStatus );
  }
  else if ( (nowTime - _actionStartTime ) > _actionMaxTime )
  {
    snprintf(msgBuffer, bufferLen , "%s Failed.[%u %u]",
                              (command == OPEN) ? "Open" : "Close", expectedStatus, actualStatus);
    testStatus = (command == OPEN) ? ErrorOpen : ErrorClose;
  }

  if( testStatus != SelfTestPending)
  {
    _bistRunning = false;
  }

  return testStatus;

}

