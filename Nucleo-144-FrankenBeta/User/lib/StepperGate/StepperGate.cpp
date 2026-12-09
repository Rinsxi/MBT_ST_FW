#include "StepperGate.h"
#include "Motor-DRV8462.h"
// #include "systemMonitor.h"


bool
StepperGate::execOK(const StepperGate::COMMAND cmd){
  bool retv;
  switch(cmd){
    case INIT:
      this->_init();
      // this->_close();
      retv = true;
      break;
    case OPEN:
      if ( _state != GateState::OPEN && _state != GateState::OPENING ){
        _motor_driver->setSpeedInStepsPerSecond(_openSpeedTarget);
        this->_open();
      }
      retv = true;
      break;

    case OPEN_FAST:
      if ( _state != GateState::OPEN && _state != GateState::OPENING ){
        _motor_driver->setSpeedInStepsPerSecond(_openFastSpeedTarget);
        this->_open();
      }
      retv = true;
      break;
    case CLOSE:
      if ( _state != GateState::CLOSED && _state != GateState::CLOSING ){
        this->_close();
      }
      retv = true;
      break;
    case OPEN_UNCONDITIONAL:
      this->_open();
      retv = true;
      break;
    case CLOSE_UNCONDITIONAL:
      this->_close();
      retv = true;
      break;
    case STOP:
      this->_stop();
      retv = true;
      break;
    default:
      retv = false;
      break;
  }

  return retv;
}


void 
StepperGate::goToPosition(long position){
  _motor_driver->setTargetPositionInSteps(position);
}

void
StepperGate::_init(){


  switch(_type){
    case SR1_BOARD_REV_1:
      //set VREF_INT_EN this is required for using the internal current limiting since we leave VREF floating
      uint8_t ctrl13 = _motor_driver->getCachedReg(DRV8462RegAddr::CTRL13);
      ctrl13 |= (1 << 1);  
      
      _motor_driver->setReg(DRV8462RegAddr::CTRL13, ctrl13);
      _motor_driver->clearFaults();
      _motor_driver->applySettings();
      _motor_driver->disableDriver();
      _motor_driver->enableSPIDirection();
      // _motor_driver->enableSPIStep();

      _motor_driver->setStepMode(_stepMode);
      _motor_driver->setSpeedInStepsPerSecond(_openSpeedTarget);
      _motor_driver->setAccelerationInStepsPerSecondPerSecond(_accelTarget);
      _motor_driver->setCurrentPercent(_currentLimitTarget);
     
      // set motorHot high for runMotor to properly initialize initial holding mode
      this->_motorHot = true;
      this->_motorHolding = false;
      this->_stop();
      break;

  }

}
void
StepperGate::_stop(){
  switch(_type){
    case SR1_BOARD_REV_1:
      _motor_driver->setCurrentPositionInSteps(0);
      _motor_driver->setTargetPositionInSteps(0);
      this->runMotor();
      // _motor_driver->disableDriver();
      _state = GateState::UNKNOWN;
      break;
    default:
      break;
  }
}

void
StepperGate::_open(){
  switch(_type){
    case SR1_BOARD_REV_1:
      _holdCurrent = _openPosHoldCurrent;
      if( _state == GateState::CLOSING ){
        int stepsToTake = _motor_driver->getCurrentPositionInSteps();
        this->_stop();
        _motor_driver->setTargetPositionInSteps(-stepsToTake);
        _motor_driver->enableDriver();
        // back to start
      }
      else {
        _motor_driver->setCurrentPercent(_currentLimitTarget);
        _motor_driver->enableDriver();
        _motor_driver->enableDriver();
        _motor_driver->setCurrentPositionInSteps(0);
        _motor_driver->setTargetPositionInSteps(-_openTravelDistance);
      }
      _state = GateState::OPENING;
      break;
    default:
      break;
  }
}

void
StepperGate::_close(){
  switch(_type){
    case SR1_BOARD_REV_1:
      _holdCurrent = _closedPosHoldCurrent;
      if( _state == GateState::OPENING ){
        int stepsToTake = _motor_driver->getCurrentPositionInSteps();
        this->_stop();
        _motor_driver->setTargetPositionInSteps(-stepsToTake);
        _motor_driver->enableDriver();
        // back to start
      }
      else {
        _motor_driver->setCurrentPercent(_currentLimitTarget);
        _motor_driver->enableDriver();
        _motor_driver->enableDriver();
        _motor_driver->setSpeedInStepsPerSecond(_closeSpeedTarget);
        _motor_driver->setCurrentPositionInSteps(0);
        _motor_driver->setTargetPositionInSteps(_closeTravelDistance);
      }
      _state = GateState::CLOSING;
      break;
    default:
      break;
  }
}

bool StepperGate::runMotor(){
  // must be called frequently for proper speed and acceleration control 
  // TODO make driver release an internal config setting per gate
  if ( _motor_driver->motionComplete() ){
    if ( _holdMotor && !_motorHolding){
      _motor_driver->enableDriver();
      _motor_driver->setCurrentPercent(_holdCurrent);
      _motor_driver->setCurrentPercent(_holdCurrent);
      _motorHolding = true;
    }
    else if ( _motorHot && !_holdMotor ){
      _motor_driver->disableDriver();
      _motor_driver->disableDriver();
      _motorHot = false;
    }
    switch (_state){
      case GateState::OPENING:
        _state = GateState::OPEN;
        break;
      case GateState::CLOSING:
        _state = GateState::CLOSED;
        break;
      default:
        break;
    }
  }
  else {
    _motorHot = true;
    _motorHolding = false;
  }
  return _motor_driver->processMovement();
}

bool StepperGate::doneMoving(){
//must be called every iteration of the main loop for proper speed and acceleration control 
  return _motor_driver->motionComplete();
}


void
StepperGate::pollTask(){
  // runAST();

}

void 
StepperGate::faultTest(EventID alarmName){
  // check fault
  if( _motor_driver->checkFault() ){
    _motor_driver->clearFaults();
    _motor_driver->clearFaults();
    g_sysMon->event( MsgType::AST, alarmName, true, 0 );
  }
  else{
    g_sysMon->event( MsgType::AST, alarmName, false, 0 );
  }
  //
}
// BeanGate::Status
// StepperGate::status(){
//   BeanGate::Status status;
//
//   switch (_type){
//     default:
//       status = this->_opening() ? BeanGate::Open : BeanGate::Closed;
//       break;
//   }
//   return status;
// }

//---------------------------------------------
//run AST
//AST events doesn't gets enabled until after POST

// void StepperGate::runAST( )
// {
//   uint32_t nowTime;
//
//   nowTime = DelayTimer::time();
//   // if ( _bistRunning              ||
//   //     (_desiredState == Unknown) ||
//   //     ((nowTime - _actionStartTime ) < _actionMaxTime) ||
//   //     ( (_type == V6_TEMPERATURE_SENSOR_R) 
//   //       && (_coolTick > _openTick) 
//   //       && (_coolTick <= _closeTick) 
//   //       && ( Constants::StepperGateHotBeansMinS(Config::id()) < _actualRoastDuration )
//   //     ) //block AST during dropping and the roast was long enough to make hot beans
//   //    )
//   // {
//   //   return;
//   // }
//   //
//   bool stuckClosed  = ( _desiredState == Open )    && ( status() != Open );
//   bool stuckOpen    = ( _desiredState == Closed )  && ( status() != Closed );
//   g_sysMon->event( MsgType::AST, EventID::StepperGateOpen, stuckOpen,    status() );
//   g_sysMon->event( MsgType::AST, EventID::StepperGateClosed, stuckClosed,  status() );
//   //
// }

//---------------------------------------------
//Start a selftest open/close action.
//This function gets called periodically and it needs to complete before timeout.

// BeanGate::SelfTestStatus StepperGate::runBIST( Status stCmd, char *msgBuffer, int bufferLen )
// {
//   uint32_t nowTime = DelayTimer::time();
//   SelfTestStatus testStatus = SelfTestPending;
//   COMMAND command = (stCmd == Open) ? StepperGate::OPEN : StepperGate::CLOSE;
//   BeanGate::Status expectedStatus = (command == OPEN) ? BeanGate::Open : BeanGate::Closed;
//   BeanGate::Status startingStatus = (command == OPEN) ? BeanGate::Closed : BeanGate::Open;
//   BeanGate::Status actualStatus = status();
//
//   //Start open/close action if it is not already started
//   if( not _bistRunning )
//   {
//
//     if( actualStatus != startingStatus )
//     {
//       snprintf(msgBuffer, bufferLen, "Bad state.Cmd=%u st=%u", command, actualStatus);
//       testStatus = ErrorState;
//     }
//     else
//     {
//       _bistRunning = true;
//
//       g_sysMon->printf(MsgType::BIST, "StepperGate test: %s\r", (command == OPEN) ? "Open" : "Close" );
//
//       //Start the action, _actionStartTime will be set in exec()
//       execOK(command);
//       testStatus = SelfTestPending;
//     }
//     return testStatus;
//   }
//
//   if( actualStatus == expectedStatus )
//   {
//     testStatus = Success;
//     snprintf(msgBuffer, bufferLen , "StepperGate state=%u", expectedStatus );
//   }
//   else if ( (nowTime - _actionStartTime ) > _actionMaxTime )
//   {
//     snprintf(msgBuffer, bufferLen , "%s Failed.[%u %u]",
//                               (command == OPEN) ? "Open" : "Close", expectedStatus, actualStatus);
//     testStatus = (command == OPEN) ? ErrorOpen : ErrorClose;
//   }
//
//   if( testStatus != SelfTestPending)
//   {
//     _bistRunning = false;
//   }
//
//   return testStatus;
//
// }
