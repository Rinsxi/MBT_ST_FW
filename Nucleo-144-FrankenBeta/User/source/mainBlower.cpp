// ---------------------------------------------------------------------------
// mainBlower.cpp
//
// provides main blower services between a VFD & kiosk using modbus
//
// ---------------------------------------------------------------------------

#include "mainBlower.h"
#include "stmGpio.h"
#include "systemMonitor.h"
// #include "modbusVFD.h"
#include "motor.h"

#define EXTRA_LOG(enable, ...)  \
do {                        \
  if(enable)                \
  {                         \
    g_sysMon->printf(__VA_ARGS__); \
  }                         \
} while(0)

MainBlower::MainBlower( BodineMotor * mbBodine, HwPwm *hwPwm) :
  _mbBodine(mbBodine), _hwPwm(hwPwm)
{

}



//--------------------------------------
Motor::Status MainBlower::setState(State newState, const bool log, const int speed )
{
  int newSpeed = speed;

  if( newState == Off && newSpeed <= 0 )
  {
    newSpeed = 0;
  }
  else if( newSpeed <= 0
           && (newState == On || newState == Forward || newState == Reverse) )
  {
    // ON or a direction command with no speed is a request to run.
    newSpeed = MIN_SPEED;
  }
  else if( newSpeed > MAX_SPEED )
  {
    newSpeed = MAX_SPEED;
  }
  else if( newSpeed > 0 && newSpeed < MIN_SPEED )
  {
    newSpeed = MIN_SPEED;
  }

  bool updateState = (_state != newState);

  if( log ){
    g_sysMon->printf("%s new state %s->%s, new speed %d->%d\r", _logHeader(), _stateStr(_state), _stateStr(newState), _speed, newSpeed);
  }

  if(updateState && _hwPwm && (newState == Off) ){
    //Off (pwm = 0) is the only state request recogizeable for a pwm motor
    newSpeed = 0;
  }
   
  if( _mbBodine ){
    // HAL_GPIO_WritePin(_mainBlowerPins.drvOff.port,_mainBlowerPins.drvOff.pin , GPIO_PIN_RESET);
    _mbBodine->setSpeed(newSpeed);
    _speed = newSpeed;
    if(_hwPwm){
      _hwPwm->setDutyCycle(_speed);
    }
  }

  else{
    _newSpeedRequest = newSpeed;  // Let poll task manage the speed change (if needed)
  }

  _state = newState;

  return Success;
}

//--------------------------------------
// Speed unit is in hzx10
Motor::Status MainBlower::setSpeed(const int speed, bool log )
{
  Motor::Status status = NotSupported;

  if(speed <= 0)
  {
    status = setState( Off, log, 0 );
  }
  else if(speed < MIN_SPEED)
  {
    status = setState( _state, log, MIN_SPEED );
  }
  else if(speed > MAX_SPEED)
  {
    status = setState( _state, log, MAX_SPEED );
  }
  else
  {
    status = setState( _state, log, speed );
  }

  return status;
}

//--------------------------------------
Motor::Status MainBlower::setDirection( State newState, bool log )
{
  return setState( newState, log, _speed );
}

//--------------------------------------
void MainBlower::pollTask()
{
  if(!_mbBodine)
  {
    updateSpeed(); // at the poll rate
  }

  /* check if speed is at the requested speed */
  if(_mbBodine != nullptr)
  {
    /* A speed of 0 means stopped. Do not promote it to MIN_SPEED.
       That runs during Reset, before Init, and spools the blower as soon
       as the main loop starts. INIT starts the motor itself. */
    if(_speed > MAX_SPEED)
    {
      _speed = MAX_SPEED;
    }
    else if(_speed > 0 && _speed < MIN_SPEED)
    {
      _speed = MIN_SPEED;
    }

    /* Do not push a 0 onto the driver. INIT commands the MCT8329 directly,
       and a 0 here would stop that motor. */
    if( _speed > 0
        && (_mbBodine->getLastSpeedCommand() != _speed) )
    {
      EXTRA_LOG(_logging, "%s: Speed discrepancy detected! Requested %d, actual %i\r", name(), _speed, _mbBodine->getLastSpeedCommand() );
      /* speed is bound from 1 to 1000 */
      _mbBodine->setSpeed(_speed); 
    }
    else 
    {
      /* Log at 0.1 Hz */
      uint32_t now = DelayTimer::time();
      if ((now - _speedOkLogTimer) >= (10000 * DelayTimer::One_msec()))
      {
        _speedOkLogTimer = now;
        EXTRA_LOG(_logging, "%s: Speed at expected value of %d\r", name(), _speed);
      }
    }
  }

  // Run AST once per second
  if( pollTick++ >= (1000 / PollPeriod_ms) )
  {
    pollTick = 0;

    if( (not _bistRunning) && _speed && ( _state != Off) )
    {
      runAST(MsgType::AST);
    }
  }
  return;
}

void MainBlower::updateSpeed()
{
  if (_newSpeedRequest != _speed)
  {
    int newSpeed = _newSpeedRequest;

    if( newSpeed > _speed ){
      // accelerate
      if( ( newSpeed - _speed ) > SpeedChangePerTick )
      {
        newSpeed = _speed + SpeedChangePerTick;
      }
    }
    else
    {
      // decelerate
      if ((_speed - newSpeed) > SpeedChangePerTick )
      {
        newSpeed = _speed - SpeedChangePerTick;
      }
    }

    // change the hardware setting for speed
    // if(_mbSerial){
    //   _speed = _newSpeedRequest;  // accleration controlled by VFD
    //   _mbSerial->queueCommand(ModbusVFD::MAIN_BLOWER, ModbusVFD::SETSPEED, _speed );
    //
    //   //Clear AST's error count for a fresh test
    //   _motorStartTime = DelayTimer::time();
    //   g_sysMon->resetEventCC(EventID::MainBlowerVFD);
    // }
    // else 
    if( _hwPwm){
      _speed = newSpeed;
      _hwPwm->setDutyCycle(_speed);
    }
    // Below generates a lot of log noise.
    // g_sysMon->printf("%s: _speed = %d\r", name(), _speed );`
  }
}
 
bool MainBlower::isMotorHealthy(){
  if (_mbBodine){
    return _mbBodine->isMotorHealthy();
  }
  else {
    return false;
  }
}

//--------------------------------------
// This function should be called after selfTestStart()
// As it takes time before VFD get to desire speed, this function
// should be called continuously.
// During 35 seconds, it will check to see if the VFD speed matches an expected value.
// If we have not reached the timeout value or desirer speed, it will return a pending status
// speedGoal is in hzx10

Motor::Status MainBlower::runBist( State directionGoal, int speedGoal, char *errorMsgBuffer, int bufferLen )
{
  Status    status = SelfTestPending;

  //Start the motor if test is not started, otherwise check the result
  // if(  (speedGoal != _speed) ||  (directionGoal != _state) )
  // {
  //   ModbusVFD::Command dirExpected =  (directionGoal == Forward) ? ModbusVFD::FORWARD : ModbusVFD::REVERSE;
  //   _bistRunning = true;
  //
  //   g_sysMon->printf(MsgType::BIST, "Starting MianBlower VFD test Expected[speedx10=%uhz  dir=%u]\r", speedGoal, dirExpected);
  //   setState( directionGoal, speedGoal );
  //
  //   return SelfTestPending;
  // }
  //
  // status = runAST(MsgType::BIST, errorMsgBuffer, bufferLen);
  //
  // if( status != SelfTestPending)
  // {
  //   _bistRunning = false;
  // }

  return status;
}

//--------------------------------------
Motor::Status MainBlower::runAST( MsgType msgType, char *errorMsgBuffer, int bufferLen)
{
  // No AST to run if not using VFD
  if(_hwPwm){
    return Success; 
  }
  return Success;
  //
  // uint32_t nowTime;
  // Status    status = SelfTestPending;
  //
  // //Wait until motor gets to steady state
  // nowTime = DelayTimer::time();
  // if ( (nowTime - _motorStartTime ) < _steadyStateTime )
  // {
  //   return SelfTestPending;
  // }
  //
  // float     current = 0;
  // int       dirActual = 0;
  // int       freqActual=0;
  // uint32_t  motorStatus = 0;
  // int       setFreq = Constants::VFD_convertFreq(Config::id(), _speed);
  // ModbusVFD::Command dirExpected =  (_direction == Forward) ? ModbusVFD::FORWARD : ModbusVFD::REVERSE;
  // bool fail;
  //
  // _mbSerial->getHertz( ModbusVFD::MAIN_BLOWER, freqActual );
  // _mbSerial->getDirection( ModbusVFD::MAIN_BLOWER, dirActual );
  // _mbSerial->getCurrent( ModbusVFD::MAIN_BLOWER, current );
  // bool fresh=_mbSerial->getStatus1(ModbusVFD::MAIN_BLOWER, motorStatus);
  //
  // //Minimum observed current is 1A when speed is 10hz.
  // //If current is below 0.2 is a possible indication that motor is running but blower is not.
  // fail = (freqActual < (setFreq-2)) || (freqActual > (setFreq+2))  ||
  //     ((setFreq > 0) && (current <= 0.2 ) ) ||
  //     (dirActual != dirExpected) ||
  //     (motorStatus != 0);
  //
  // g_sysMon->event( msgType, EventID::MainBlowerVFD, fail, freqActual );
  //
  // if( fail )
  // {
  //   status = UnknownError;
  //   if( errorMsgBuffer )
  //   {
  //     snprintf(errorMsgBuffer, bufferLen , "HZx10[%u %u] dir[%u %u] st=0x%04X A=%3.1f",
  //                               _speed, freqActual, dirExpected, dirActual, motorStatus, current );
  //   }
  // }
  // else
  // {
  //   status = Success;
  //   if( errorMsgBuffer )
  //   {
  //     snprintf(errorMsgBuffer, bufferLen , "HZx10[%u %u] dir[%u %u]", _speed, freqActual, dirExpected, dirActual );
  //   }
  // }
  //
  // return status;
}

// void MainBlower::_configurePins(){
//   GPIO_InitTypeDef GPIO_InitStruct = {0};
//   // __HAL_RCC_GPIOC_CLK_ENABLE();
//   // __HAL_RCC_GPIOH_CLK_ENABLE();
//   // // __HAL_RCC_GPIOA_CLK_ENABLE();
//   // __HAL_RCC_GPIOB_CLK_ENABLE();
//   // // __HAL_RCC_GPIOD_CLK_ENABLE();
//   // __HAL_RCC_GPIOE_CLK_ENABLE();
//   // __HAL_RCC_GPIOF_CLK_ENABLE();
//
//   GPIO_InitStruct.Pin = _mainBlowerPins.wake.pin;
//   GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
//   GPIO_InitStruct.Pull = GPIO_NOPULL;
//   GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
//   HAL_GPIO_Init(_mainBlowerPins.wake.port, &GPIO_InitStruct);
//   //set high
//
//   // configure drvOff pin
//   GPIO_InitStruct.Pin = _mainBlowerPins.drvOff.pin;
//   GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
//   GPIO_InitStruct.Pull = GPIO_NOPULL;
//   GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
//   HAL_GPIO_Init(_mainBlowerPins.drvOff.port, &GPIO_InitStruct);
//   //set high
//
//   //configure nFault input pin
//   GPIO_InitStruct.Pin = _mainBlowerPins.nFault.pin;
//   GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
//   GPIO_InitStruct.Pull = GPIO_NOPULL;
//   HAL_GPIO_Init(_mainBlowerPins.nFault.port, &GPIO_InitStruct);
//   //set high
//
//   //configure enable pin
//   GPIO_InitStruct.Pin = _mainBlowerPins.dir.pin;
//   GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
//   GPIO_InitStruct.Pull = GPIO_NOPULL;
//   GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
//   HAL_GPIO_Init(_mainBlowerPins.dir.port, &GPIO_InitStruct);
//
//   HAL_GPIO_WritePin(_mainBlowerPins.wake.port,_mainBlowerPins.wake.pin , GPIO_PIN_SET);
//   HAL_GPIO_WritePin(_mainBlowerPins.drvOff.port,_mainBlowerPins.drvOff.pin , GPIO_PIN_SET);
//   HAL_GPIO_WritePin(_mainBlowerPins.dir.port,_mainBlowerPins.dir.pin , GPIO_PIN_RESET);
// }
