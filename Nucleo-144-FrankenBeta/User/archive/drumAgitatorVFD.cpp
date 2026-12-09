// ---------------------------------------------------------------------------
// drumAgitatorVFD.cpp
//
//    provides Drum Agitator servies between a VFD & kiosk 
//
// Notes:
//   Overlaid on virtual class "DrumAgitator" for commonality with KB version.
//   
//   - Speed Control uses a scalar input 0..max where 1000 is considered 100% of normal operating speed.
//        For a v1 roaster, the normal is 65Hz at the motor, 65 rpm at in the drum.
//
// Created: 9/9/2019 
// ---------------------------------------------------------------------------


#include "drumAgitatorVFD.h"
#include "systemMonitor.h"
#include "motor.h"
#include "modbusVFD.h"
#include "ModVFD_GS1.h"

#define DA_DEBUG


DrumAgitatorVFD::DrumAgitatorVFD( mbComms * mbus ) :
  _mbus(mbus)
{
//  setState(DrumAgitator::OFF, 0);
}



Motor::Status DrumAgitatorVFD::setState(State newState, const int speed)
{
  int newSpeed = speed;
  bool updateState = (_state != newState);

  if ( _doLog ){
    g_sysMon->printf("%s new state %s->%s, new speed %d->%d\r", _logHeader,  _stateStr(_state), _stateStr(newState), _speed, newSpeed);
  }

  if (updateState)  
  {
      switch(newState) {
        case Off: // turn off...
           _mbus->queueCommand(ModbusVFD::DRUM_AGITATOR, ModbusVFD::STOP );
	         break;
        case Forward: // go forward
           _mbus->queueCommand(ModbusVFD::DRUM_AGITATOR, ModbusVFD::FORWARD);
           _mbus->queueCommand(ModbusVFD::DRUM_AGITATOR, ModbusVFD::START );
           _direction = Forward;
           break;
        case Reverse: // go backward
           _mbus->queueCommand(ModbusVFD::DRUM_AGITATOR, ModbusVFD::REVERSE);
           _mbus->queueCommand(ModbusVFD::DRUM_AGITATOR, ModbusVFD::START );
           _direction = Reverse;
           break;
        default:  // unknown value
           break;
      }

      //Clear AST's error count for a fresh test
      _motorStartTime = DelayTimer::time();
      g_sysMon->resetEventCC(EventID::DrumAgNonCrit);
      g_sysMon->resetEventCC(EventID::DrumAgCritical);
  }

  if (newSpeed != _speed)
  {
    _mbus->queueCommand(ModbusVFD::DRUM_AGITATOR, ModbusVFD::SETSPEED, newSpeed );

    //Clear AST's error count for a fresh test
    _motorStartTime = DelayTimer::time();
    g_sysMon->resetEventCC(EventID::DrumAgNonCrit);
    g_sysMon->resetEventCC(EventID::DrumAgCritical);
  }

  _state = newState;
  _speed = newSpeed;

  return Success;
}


Motor::Status DrumAgitatorVFD::setSpeed(const int speed)
{
  return setState( _state, speed );
}


Motor::Status DrumAgitatorVFD::setDirection( State newState )
{
  if ( _doLog ){
    g_sysMon->printf("%s: setDirection %s\r", _logHeader, _stateStr(newState));
  }

  return setState( newState, _speed) ;
}


void DrumAgitatorVFD::pollTask()
{

  //Don't do AST, if motor is off or if BIST is active.
  if( (not _bistRunning) && _speed && ( _state != Off) )
  {
    runAST(MsgType::AST);
  }
  return;
}


//--------------------------------------
// This function should be called after selfTestStart()
// As it takes time before VFD get to desire speed, this function
// should be called continuously.
// During 35 seconds, it will check to see if the VFD speed matches an expected value.
// If we have not reached the timeout value or desirer speed, it will return a pending status

Motor::Status DrumAgitatorVFD::runBist( State directionGoal, int speedGoal, char *errorMsgBuffer, int bufferLen )
{
  Status status = SelfTestPending;

  //Start the motor if test is not started, otherwise check the result
  if( (speedGoal != _speed) ||  (directionGoal != _state))
  {
    ModbusVFD::Command dirExpected =  (directionGoal == Forward) ? ModbusVFD::FORWARD : ModbusVFD::REVERSE;
    int   rpmExpectedInt = int(ModVFD_GS1::drumAgitatorExpectedRPM( Config::id(), speedGoal)*10);
    _bistRunning = true;

    g_sysMon->printf(MsgType::BIST, "Starting drum Agitator VFD test expected[speed=%u rpm=%u dir=%u]\r", speedGoal, rpmExpectedInt, dirExpected  );
    setState( directionGoal, speedGoal );

    return SelfTestPending;
  }

  status = runAST(MsgType::BIST, errorMsgBuffer, bufferLen);

  if( status != SelfTestPending)
  {
    _bistRunning = false;
  }

  return status;
}


// Private functions

//--------------------------------------
Motor::Status DrumAgitatorVFD::runAST(MsgType msgType, char *errorMsgBuffer, int bufferLen )
{
  uint32_t nowTime;
  Status status = SelfTestPending;

  //Wait until motor gets to steady state
  nowTime = DelayTimer::time();
  if ( (nowTime - _motorStartTime ) < _steadyStateTime )
  {
    return SelfTestPending;
  }

  //Convert from HZ to RPM.
  int rpmExpectedInt = int(ModVFD_GS1::drumAgitatorExpectedRPM( Config::id(), _speed)*10);
  //This conversion was originally for freq, but it works for RPM too
  rpmExpectedInt = Constants::drumAgitatorSpeedRatio_Hz(Config::id(), rpmExpectedInt);
  float     rpm = 0;
  float     current = 0;
  int       dirActual = 0;
  int       rpmActualInt= 0;
  uint32_t  motorStatus = 0;

  ModbusVFD::Command dirExpected =  (_direction == Forward) ? ModbusVFD::FORWARD : ModbusVFD::REVERSE;

  _mbus->getRPM( ModbusVFD::DRUM_AGITATOR, rpm );
  _mbus->getDirection( ModbusVFD::DRUM_AGITATOR, dirActual );
  _mbus->getStatus1(ModbusVFD::DRUM_AGITATOR, motorStatus);
  _mbus->getCurrent( ModbusVFD::DRUM_AGITATOR, current );

  rpmActualInt = int(rpm * 10);

  // If current is below 0.2 is a possible indication that motor is running but agitator is not.
  // If current is >=1.0, failure is imminent. RFW-269
  bool criticalFailure = motorStatus != 0
                      || ((_speed > 0) && (current <= 0.2 ))
                      || (dirActual != dirExpected)
                      || (current >= 1);

  // Non-Critical Failure
  // Minimum observed current is 0.8 when speed is 100%.
  bool nonCriticalFailure = (std::abs(rpmActualInt - rpmExpectedInt) > 2)
                      || (current >= 0.8);

  g_sysMon->event( msgType, EventID::DrumAgCritical, criticalFailure, motorStatus );
  g_sysMon->event( msgType, EventID::DrumAgNonCrit, nonCriticalFailure, motorStatus );

  if( criticalFailure ){
    status = UnknownError;
    if( errorMsgBuffer )
    {
      snprintf(errorMsgBuffer, bufferLen , "rpm[%u %u] dir[%u %u] st=0x%04lx A=%3.1f",
                                  rpmExpectedInt, rpmActualInt, dirExpected, dirActual, motorStatus, current);
    }
  }

  else if( nonCriticalFailure )
  {
    status = UnknownError;
    if( errorMsgBuffer )
    {
      snprintf(errorMsgBuffer, bufferLen , "rpm[%u %u] dir[%u %u] st=0x%04lx A=%3.1f",
                                  rpmExpectedInt, rpmActualInt, dirExpected, dirActual, motorStatus, current);
    }
  }
  else
  {
    status = Success;
    if( errorMsgBuffer )
    {
      snprintf(errorMsgBuffer, bufferLen , "rpm[%u %u] dir[%u %u]", rpmExpectedInt, rpmActualInt, dirExpected, dirActual );
    }
  }

  return status;
}


