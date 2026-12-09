#include "drumAgitatorStepper.h"
#include "hardwareDefines.h"
#include "msgTables.h"
#include "systemMonitor.h"
#include "retStatus.h"

DrumAgitatorStepper::DrumAgitatorStepper( DRV8711_StepperDriver * motor_driver, ISense resistorVal, HwPwm * stepPwm)
  : _motor_driver(motor_driver), _stepPwm(stepPwm), _timerBasePeriod(RampEndPeriod()) {

    switch ( resistorVal ){
      case ISense::R_30_mOhm:
      {
        // _stepMode       = DRV8711StepMode::MicroStep256;
        _stepMode       = DRV8711StepMode::MicroStep8;
        _currentPercent = FAST_MAX_PWR_PRCNT;
        _motor_driver->setDecayMode(DRV8711DecayMode::ForceFast);
        _motor_driver->setDecayTime(0x05);
        _motor_driver->setTimeOff(0x10);
        _motor_driver->setISenseGain(0b01);
        _motor_driver->setStallThreshold(FAST_STALL_THRESHOLD);
        break;
      }
      case ISense::R_100_mOhm:
      {
        _stepMode       = DRV8711StepMode::MicroStep64;
        _currentPercent = 100;
        break;
      }
    }
    // _motor_driver->chip_wake();
    // HAL_Delay(1000);
    _motor_driver->clearFaults();
    _motor_driver->applySettings();
    // _motor_driver->enableDriver();
    _motor_driver->setStepMode(_stepMode);

    // _motor_driver->enableSPIStep();
    _motor_driver->disableSPIStep();
    // _motor_driver->enableDriver();
    _motor_driver->setCurrentPercent(_currentPercent);

    _motor_driver->setCurrentPositionInSteps(0);
    _motor_driver->setSpeedInStepsPerSecond(_targetSpeed);
    _motor_driver->setAccelerationInStepsPerSecondPerSecond(_targetAccel);
   
    _motor_driver->disableDriver();

    // HAL_Delay(100);
    // _motor_driver->chip_sleep();
    /* set regular speed */
    extern TIM_HandleTypeDef   htim13; // SR1 Drum Agitator
    __HAL_TIM_SET_COMPARE(&htim13, TIM_CHANNEL_1 , _timerBasePeriod/2);
    __HAL_TIM_SET_AUTORELOAD(&htim13, _timerBasePeriod);
    HAL_TIM_PWM_Start(&htim13, TIM_CHANNEL_1);
  };

RetStatus DrumAgitatorStepper::elevatePower(void)
{
  RetStatus status = RetStatus::OK;

  if(_newPowerPercent > _maxPowerPercentage)
  {
    /* out of range, e.g. left over from a profile change that lowered
       _maxPowerPercentage -- bring it back within range */
    _newPowerPercent = _maxPowerPercentage;
  }
  else if(_newPowerPercent < _maxPowerPercentage)
  {
    _newPowerPercent += _powerIncrement;
    if(_newPowerPercent > _maxPowerPercentage)
    {
      _newPowerPercent = _maxPowerPercentage;
    }
  }
  else
  {
    /* were at max power percentage already */
    status = RetStatus::LIMIT_REACHED;
  }

  if(status == RetStatus::OK)
  {
    /* setCurrentPercent() verifies the write against the driver (with a
       retry) and only commits _currentPercent once it's confirmed */
    Motor::Status setStatus = setCurrentPercent((float)_newPowerPercent);

    /* if it wasn't set, try again */
    if(setStatus != Motor::Status::Success)
    {
      setStatus = setCurrentPercent((float)_newPowerPercent);
    }

    if(setStatus == Motor::Status::Success)
    {
      status = RetStatus::OK;
    }
    else
    {
      /* torque was never verified; keep _newPowerPercent in sync with what
         the driver actually has, i.e. the last confirmed _currentPercent */
      _newPowerPercent = (uint16_t)_currentPercent;
      status = RetStatus::DRIVER_ERROR;
    }
  }

  return status;
}

RetStatus DrumAgitatorStepper::lowerPower(void)
{
  RetStatus status = RetStatus::OK;

  if(_newPowerPercent < _minPowerPercentage)
  {
    /* out of range, e.g. left over from a profile change that raised
       _minPowerPercentage -- bring it back within range */
    _newPowerPercent = _minPowerPercentage;
  }
  else if(_newPowerPercent > _minPowerPercentage)
  {
    _newPowerPercent -= _powerIncrement;
    if(_newPowerPercent < _minPowerPercentage)
    {
      _newPowerPercent = _minPowerPercentage;
    }
  }
  else
  {
    /* were at min power percentage already */
    status = RetStatus::LIMIT_REACHED;
  }

  if(status == RetStatus::OK)
  {
    /* setCurrentPercent() verifies the write against the driver (with a
       retry) and only commits _currentPercent once it's confirmed */
    Motor::Status setStatus = setCurrentPercent((float)_newPowerPercent);

    /* if it wasn't set, try again */
    if(setStatus != Motor::Status::Success)
    {
      setStatus = setCurrentPercent((float)_newPowerPercent);
    }

    if(setStatus == Motor::Status::Success)
    {
      status = RetStatus::OK;
    }
    else
    {
      /* torque was never verified; keep _newPowerPercent in sync with what
         the driver actually has, i.e. the last confirmed _currentPercent */
      _newPowerPercent = (uint16_t)_currentPercent;
      status = RetStatus::DRIVER_ERROR;
    }
  }

  return status;
}

RetStatus DrumAgitatorStepper::setForwardDirection(void)
{
  RetStatus status = RetStatus::OK;
  State dir = State::Forward;

  /* set direction */
  setDirection(dir);

  /* check if direction was set */
  status = _motor_driver->isDirectionSet();

  /* if direction was not set, try again */
  if(status != RetStatus::OK)
  {
    /* try setting again  */
    setDirection(dir);
    
      /* check if direction was set */
    status = _motor_driver->isDirectionSet();
  }

  return status;
}

RetStatus DrumAgitatorStepper::setReverseDirection(void)
{
  RetStatus status = RetStatus::OK;
  State dir = State::Reverse;

  /* set direction */
  setDirection(dir);

  /* check if direction was set */
  status = _motor_driver->isDirectionSet();

  /* if direction was not set, try again */
  if(status != RetStatus::OK)
  {
    /* try setting again  */
    setDirection(dir);
    
      /* check if direction was set */
    status = _motor_driver->isDirectionSet();
  }

  return status;
}

RetStatus DrumAgitatorStepper::flipDirection(void)
{
  RetStatus status = RetStatus::OK;
  State dir = (_direction == State::Reverse) ? State::Forward : State::Reverse;

  /* set flipped direction */
  Motor::Status setStatus = setDirection(dir);

  /* if direction was not set, try again */
  if(setStatus != Motor::Status::Success)
  {
    setStatus = setDirection(dir);
  }

  status = (setStatus == Motor::Status::Success) ? RetStatus::OK : RetStatus::DRIVER_ERROR;

  return status;
}


bool DrumAgitatorStepper::motorActive(void)
{
  return (_motorState != Motor::State::Off);
}

void DrumAgitatorStepper::checkErrorStates()
{
  static bool firstRun = true;
  static uint32_t logUartTs = 0;

  if(firstRun)
  {
    firstRun = false;
    logUartTs = _motor_driver->getMicros();
  }
  
  /* if motor is running and board revision is MAIN_BD_C1+ */
  if( Config::sr1MainBdC1plus() )
  {
    // /* get stall status */
    _motor_driver->readStatus(_motDrvrStatus);

    /* update latched status   */
    _latchedStatus |= _motDrvrStatus.status;

    if( (_motor_driver->getMicros() - logUartTs) >= LogUartBroadcastUs)
    {
      if(_latchedStatus != 0)
      {
        /* output a fault on the log  */
        g_sysMon->printf( MsgType::INFO, "DrumAgErrCheck: 0x%04X\r", _latchedStatus);

        /* reset latched status */
        _latchedStatus = 0;
      }
      
      /* reset timestamp */
      logUartTs = _motor_driver->getMicros();
    }

    /* run stall stall state machine  */
    stallStateMachine();

    /* run other error states sm */

    /* if there were any errors we can clear them here  */
    if(_motDrvrStatus.clearableFault)
    {
      _motor_driver->clearFaults();
    }
  }
  else
  {
    /* not a C1 plus board */
  }
}



void DrumAgitatorStepper::pollTask(){
  _rampUpdate();
  //checkErrorStates();
}

Motor::Status DrumAgitatorStepper::initialize(){
  // _motor_driver->applySettings();
  // _motor_driver->setStepMode(_stepMode);
  // _motor_driver->setCurrentPercent(_currentPercent);
  // _motor_driver->setSpeedInStepsPerSecond(_targetSpeed);
  // _motor_driver->setAccelerationInStepsPerSecondPerSecond(_targetAccel);

  return Success;
} 

Motor::Status DrumAgitatorStepper::setSpeed(int const speed, const bool log ) {return this->setSpeed(speed);}
Motor::Status DrumAgitatorStepper::setSpeed(int const speed)
{
  Status retStatus = NotSupported;
  
  return retStatus;
}


Motor::Status DrumAgitatorStepper::setDirection( const State direction, const bool log){ return this->setDirection(direction); }
Motor::Status DrumAgitatorStepper::setDirection( const State direction)
{
  Motor::Status retStatus = Motor::Status::NotSupported;

  if(direction == Motor::State::Forward || direction == Motor::State::Reverse)
  {
    bool dirBit = (direction == Motor::State::Reverse);

    _motor_driver->setDirection(dirBit);

    /* check if direction was set */
    RetStatus status = _motor_driver->isDirectionSet();

    /* if direction was not set, try again */
    if(status != RetStatus::OK)
    {
      _motor_driver->setDirection(dirBit);
      status = _motor_driver->isDirectionSet();
    }

    if(status == RetStatus::OK)
    {
      /* driver confirmed the write actually applied */
      this->_direction = direction;
      retStatus = Motor::Status::Success;
    }
    else
    {
      /* the write never verified, so we don't actually know what the driver
         did (this may have been an idempotent call, not a flip). _direction
         already holds the last verified state, so leave it as-is rather
         than guess. */
      retStatus = Motor::Status::UnknownError;
    }
  }

  return retStatus;
}
/**
 * Setting the motor state using _hwpwm
 *
 */
Motor::Status DrumAgitatorStepper::setState(State state, const bool log, int const speed) {return this->setState(state, speed);}
Motor::Status DrumAgitatorStepper::setState(State state, int const speed)
{

  Status retStatus = Success;

  switch(state){
    case Init:
      _motor_driver->clearFaults();
      _motor_driver->applySettings();
      // _motor_driver->enableDriver();
      _motor_driver->setStepMode(_stepMode);

      // _motor_driver->enableSPIStep();
      // _motor_driver->disableSPIStep();
      //
      // _motor_driver->enableDriver();
      _motor_driver->setCurrentPercent(_currentPercent);

      _motor_driver->setCurrentPositionInSteps(0);
      _motor_driver->setSpeedInStepsPerSecond(_targetSpeed);
      _motor_driver->setAccelerationInStepsPerSecondPerSecond(_targetAccel);
      break;   


    case On:
    case Forward:
    case Idle:
    case Fast:
    {
      _state = state;
      setFastSpeed();
      moveMotor();
      break;
    }
    case Slow:
    {
      _state = state;
      setSlowSpeed();
      moveMotor();
      break;
    }
    case Slower:
    {
      _state = state;
      setSlowerSpeed();
      moveMotor();
      break;
    }
    case Off:
      _state = state;
      _motor_driver->setCurrentPositionInSteps(0);
      _motor_driver->setTargetPositionInSteps(0);
      _motor_driver->disableDriver();
      /* reset ramp so next start begins from scratch */
      _currentPeriod = RampStartPeriod;
      if(_stepPwm) { _stepPwm->setFrequency(_currentPeriod); }
      g_sysMon->printf("%s OFF\r", _name );
      break;  
    case Reverse:
    default:
      g_sysMon->printf("%s Unsupported command recieved\r", _name );
      retStatus = NotSupported;
      break;
  }

  if(retStatus == Success){
    _motorState = state;
  }

  return retStatus;
}

Motor::Status DrumAgitatorStepper::setStallThreshold(uint8_t threshold)
{
  _stallThreshold = threshold;
  _motor_driver->setStallThreshold(_stallThreshold);
  return Success;
}

Motor::Status DrumAgitatorStepper::setCurrentPercent(float percent)
{
  Status retStatus = NotSupported;

  if(percent >= 0 && percent <= 100)
  {
    _motor_driver->setCurrentPercent(percent);

    /* check if torque was set */
    RetStatus status = _motor_driver->isTorqueSet();

    /* if motor torque was not set, try again */
    if(status != RetStatus::OK)
    {
      _motor_driver->setCurrentPercent(percent);
      status = _motor_driver->isTorqueSet();
    }

    if(status == RetStatus::OK)
    {
      /* driver confirmed the write actually applied */
      _currentPercent = percent;
      retStatus = Success;
    }
    else
    {
      /* torque was never verified; leave _currentPercent reflecting what
         the driver is still actually running at */
      retStatus = UnknownError;
    }
  }

  return retStatus;
}

void DrumAgitatorStepper::setFastSpeed(void)
{
  /* reset ramp to start from slow speed */
  _targetPeriod = _timerBasePeriod;
  _currentPeriod = RampStartPeriod;
  if(_stepPwm) { _stepPwm->setFrequency(_currentPeriod); }

  /* set max, min power and increment */
  _maxPowerPercentage = FAST_MAX_PWR_PRCNT;
  _minPowerPercentage = FAST_MIN_PWR_PRCNT;
  _powerIncrement = FAST_PWR_INCREMENT;

  /* set the motor current and stall threshold; only trust the new min once
     the driver has confirmed it, otherwise sync to what was last confirmed
     so _newPowerPercent doesn't desync from _currentPercent */
  _newPowerPercent = (setCurrentPercent(FAST_MIN_PWR_PRCNT) == Motor::Status::Success) ?
                      _minPowerPercentage : (uint16_t)_currentPercent;

  /* fast speed uses the strict confirmed stall limit */
  _maxConfirmedStallCount = NormalMaxConfirmedStallCount;

  /* stall threshold must change based on the speed */
  setStallThreshold(FAST_STALL_THRESHOLD);
}

void DrumAgitatorStepper::setSlowSpeed(void)
{
  /* reset ramp to start from slow speed */
  _targetPeriod = _timerBasePeriod*2;
  _currentPeriod = RampStartPeriod;
  if(_stepPwm) { _stepPwm->setFrequency(_currentPeriod); }

  /* set max, min power and increment */
  _maxPowerPercentage = SLOW_MAX_PWR_PRCNT;
  _minPowerPercentage = SLOW_MIN_PWR_PRCNT;
  _powerIncrement = SLOW_PWR_INCREMENT;

  /* set the motor current and stall threshold; only trust the new min once
     the driver has confirmed it, otherwise sync to what was last confirmed
     so _newPowerPercent doesn't desync from _currentPercent */
  _newPowerPercent = (setCurrentPercent(SLOW_MIN_PWR_PRCNT) == Motor::Status::Success) ?
                      _minPowerPercentage : (uint16_t)_currentPercent;

  /* slow speed uses the strict confirmed stall limit */
  _maxConfirmedStallCount = NormalMaxConfirmedStallCount;

  /* stall threshold must change based on the speed */
  setStallThreshold(SLOW_STALL_THRESHOLD);
}

void DrumAgitatorStepper::setSlowerSpeed(void)
{
  /* reset ramp to start from slow speed */
  _targetPeriod = _timerBasePeriod*4;
  _currentPeriod = RampStartPeriod;
  if(_stepPwm) { _stepPwm->setFrequency(_currentPeriod); }

  /* set max, min power and increment */
  _maxPowerPercentage = SLOWER_MAX_PWR_PRCNT;
  _minPowerPercentage = SLOWER_MIN_PWR_PRCNT;
  _powerIncrement = SLOWER_PWR_INCREMENT;

  /* set the motor current and stall threshold; only trust the new min once
     the driver has confirmed it, otherwise sync to what was last confirmed
     so _newPowerPercent doesn't desync from _currentPercent */
  _newPowerPercent = (setCurrentPercent(SLOWER_MIN_PWR_PRCNT) == Motor::Status::Success) ?
                      _minPowerPercentage : (uint16_t)_currentPercent;

  /* slower speed allows effectively unlimited confirmed stalls */
  _maxConfirmedStallCount = SlowerMaxConfirmedStallCount;

  /* stall threshold must change based on the speed */
  setStallThreshold(SLOWER_STALL_THRESHOLD);
}



void DrumAgitatorStepper::moveMotor(void)
{
  // _motor_driver->chip_wake();

  // very gross hack to compensate for lost enableDriver command due to bus switching
  // call it twice
  _motor_driver->enableDriver();
  _motor_driver->enableDriver();

  _stallFreeCycles = 0;
  _stallRecoveryCount = 0;
  if( _powerMode == PowerMode::HIGH ){
    _motor_driver->setCurrentPercent(_currentPercent);
    _powerMode = PowerMode::LOW;
  }
  _motor_driver->setCurrentPositionInSteps(0);
  // 126 mill ~ 5 hours at 7000 spm, enough never to reach target before end of roast
  _motor_driver->setTargetPositionInSteps(-126000000);
  g_sysMon->printf("%s ON\r", _name );
}
 
void DrumAgitatorStepper::selfTest(){
  // check fault
  if( _motor_driver->checkFault() ){
    _motor_driver->clearFaults();
    _motor_driver->clearFaults();
    g_sysMon->event( MsgType::AST, EventID::DrumAgNonCrit, true, 0 );
  }
  else{
    g_sysMon->event( MsgType::AST, EventID::DrumAgNonCrit, false, 0 );
  }
  //
}

void DrumAgitatorStepper::setTargetPeriod(uint32_t period)
{
  _targetPeriod = period;
  g_sysMon->printf("DrumAgPeriod: target=%u\r", (unsigned)period);
}

DRV8711StepMode DrumAgitatorStepper::stepModeFromMicrostepDivisor(uint16_t microstepDivisor)
{
  switch(microstepDivisor) {
    case 1:   return DRV8711StepMode::FullStep;
    case 2:   return DRV8711StepMode::HalfStep;
    case 4:   return DRV8711StepMode::MicroStep4;
    case 8:   return DRV8711StepMode::MicroStep8;
    case 16:  return DRV8711StepMode::MicroStep16;
    case 32:  return DRV8711StepMode::MicroStep32;
    case 64:  return DRV8711StepMode::MicroStep64;
    case 128: return DRV8711StepMode::MicroStep128;
    case 256: return DRV8711StepMode::MicroStep256;
    default:  return DRV8711StepMode::MicroStep16;
  }
}

void DrumAgitatorStepper::setMotorParams(uint16_t maxPowerPct, uint8_t stallThreshold, uint32_t period, uint16_t microstepDivisor)
{
  if(maxPowerPct > 100) { maxPowerPct = 100; }
  _currentPercent = maxPowerPct;
  _motor_driver->setCurrentPercent((float)maxPowerPct);
  _motor_driver->setStallThreshold(stallThreshold);
  _timerBasePeriod = period;
  _stepMode = stepModeFromMicrostepDivisor(microstepDivisor);
  _motor_driver->setStepMode(_stepMode);
  g_sysMon->printf("DrumAgParams: maxPwr=%u%%, stallThresh=%u, period=%u, microstep=%u\r",
                   (unsigned)maxPowerPct, (unsigned)stallThreshold, (unsigned)period, (unsigned)microstepDivisor);
}

void DrumAgitatorStepper::_rampUpdate(void)
{
  if(!motorActive() || !_stepPwm) { return; }

  if(_currentPeriod > _targetPeriod)
  {
    if(_currentPeriod < _targetPeriod + RampStep)
    {
      _currentPeriod = _targetPeriod;
    }
    else
    {
      _currentPeriod -= RampStep;
    }
    _stepPwm->setFrequency(_currentPeriod);
  }
}
