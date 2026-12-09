/**
 *******************************************************************************
 * @file    drumAgitatorStepperStallSM.cpp
 * @author  Hugo Quiroz
 * @date    2025-10-30 15:32:18
 * @brief   
 *******************************************************************************
 */

/*******************************************************************************
 * INCLUDES
*******************************************************************************/
#include "drumAgitatorStepper.h"
#include "systemMonitor.h"

/*******************************************************************************
 * EXTERN VARIABLES
 *******************************************************************************/

/*******************************************************************************
 * PRIVATE MACROS AND DEFINES
 *******************************************************************************/

/*******************************************************************************
 * PRIVATE TYPEDEFS
 *******************************************************************************/

/*******************************************************************************
 * STATIC VARIABLES
 *******************************************************************************/

/*******************************************************************************
 * GLOBAL VARIABLES
 *******************************************************************************/

/*******************************************************************************
 * STATIC FUNCTION PROTOTYPES
 *******************************************************************************/

/*******************************************************************************
 * PRIVATE FUNCTIONS
 *******************************************************************************/
void DrumAgitatorStepper::resetStallState(void)
{
  _stallState = StallState::NONE;
  _prevStallState = StallState::NONE;
  _nextStallState = StallState::INIT;
}

bool DrumAgitatorStepper::enteringStallState(void)
{
  return (_stallState != _prevStallState);
}

void DrumAgitatorStepper::stallStateTransition(void)
{
    _prevStallState = _stallState;
    if( (_nextStallState != _stallState)
        && (_nextStallState != StallState::NONE) )
    {
      _stallState = _nextStallState;
      _nextStallState = StallState::NONE;
    }
}

void DrumAgitatorStepper::stallSMInit(void)
{
  if(enteringStallState())
  {
    g_sysMon->printf( MsgType::INFO, "DrumAgStallSM: INIT\r");
  }

  /* reset power percentage */
  _newPowerPercent = (uint16_t)_currentPercent;

  /*  
      reset state cycle before entering low power, this is to add blanking time
      at motor startup.
  */
  _stateCycleCount = 0;

  /* reset confirmed stall count for this roast cycle */
  _confirmedStallCount = 0;

  /* reset count since first stall for this roast cycle */
  _countSinceLastTs = 0;

  /* once initialization is complete go to low power mode */
  _nextStallState = StallState::LOW_POWER;
}

void DrumAgitatorStepper::stallSMLowPower(void)
{
  if(enteringStallState())
  {
    g_sysMon->printf( MsgType::INFO, "DrumAgStallSM: LOW_POWER\r");

    /* reset exit state count */
    _exitStateCount = 0;

    /* reset consecutive stall count */
    _possibleStallsCount = 0;
  }

  if( _motDrvrStatus.latchedStallDetected 
      && (_stateCycleCount >= 2/* blanking time for motor startup */) )
  {
    /* increment consecutive stall count */
    _possibleStallsCount++;
    if(_possibleStallsCount >= 2)
    {
      /* increment confirmed stalls */
      _confirmedStallCount++;

      /* elevate power percentage */
      RetStatus status = elevatePower();

      g_sysMon->printf("DrumAgStallSM: powerPercent = %i\n", _newPowerPercent);

      if(status == RetStatus::OK)
      {
        /* go to elevated power mode  */
        _nextStallState = StallState::ELEVATED_POWER;
      }
      else if( status == RetStatus::LIMIT_REACHED)
      {
        /* already at max power; transition to HIGH_POWER state */
        _highPowerTs = _motor_driver->getMicros();
        _countSinceLastTs = _confirmedStallCount;
        _nextStallState = StallState::HIGH_POWER;
      }
      else
      {
        /*  failed command */
        _exitStateCount++;
        if(_exitStateCount < MaxExitStateCount)
        {
          /* nothing much to do, try again next cycle */
        }
        else
        {
          _nextStallState = StallState::SHUTDOWN;
        }
      }
    }
  }
  else
  {
    /* set event to pass or fail depending on status of stall */
    g_sysMon->event( MsgType::AST, EventID::DrumAgMotorStall, SysMonResult::Pass, 0 );

    /* clear consecutive stall count */
    _possibleStallsCount = 0;
  }

  /* increment state cycle count */
  _stateCycleCount++;
}


void DrumAgitatorStepper::stallSMElevatedPower(void)
{
  if(enteringStallState())
  {

    _possibleStallsCount = 0;

    _exitStateCount = 0;

    _healingCounter = 0;

    g_sysMon->printf( MsgType::INFO, "DrumAgStallSM: ELEVATED_POWER\r");
  }

  if( _motDrvrStatus.latchedStallDetected )
  {
    /* increment consecutive stall count */
    _possibleStallsCount++;
    if(_possibleStallsCount >= 2)
    {
      /* elevate power percentage */
      RetStatus status = elevatePower();

      if(status == RetStatus::OK)
      {
        g_sysMon->printf("DrumAgStallSM: powerPercent = %i\n", _newPowerPercent);

        if(_newPowerPercent >= _maxPowerPercentage)
        {
          /* if weve reached max power go to high power state */
          _nextStallState = StallState::HIGH_POWER;

          /*  get timestamp for high power  */
          _highPowerTs = _motor_driver->getMicros();

          /* if going to high power set count since last ts to confirmed counts */
          _countSinceLastTs = _confirmedStallCount;
        }
      }
      else if( status == RetStatus::LIMIT_REACHED)
      {
       /* already at max power; transition to HIGH_POWER state */
        _highPowerTs = _motor_driver->getMicros();
        _countSinceLastTs = _confirmedStallCount;
        _nextStallState = StallState::HIGH_POWER;
      }
      else
      {
        /*  failed command */
        _exitStateCount++;
        if(_exitStateCount < MaxExitStateCount)
        {
          /* nothing much to do, try again next cycle */
        }
        else
        {
          _nextStallState = StallState::SHUTDOWN;
        }
      }
    }
  }
  else
  {
    /* set event to pass or fail depending on status of stall */
    g_sysMon->event( MsgType::AST, EventID::DrumAgMotorStall, SysMonResult::Pass, 0 );

    /* clear consecutive stall count */
    _possibleStallsCount = 0;

    /* add a healing counter*/
    _healingCounter++;
    if(_healingCounter >= HealingCounterCycleCount)
    {
      /* ready to de-escalate power */
      RetStatus status = lowerPower();

      if(status == RetStatus::OK)
      {
        /* log print when changing power */
        g_sysMon->printf("DrumAgStallSM: powerPercent = %i\n", _newPowerPercent);

        if(_newPowerPercent <= _minPowerPercentage)
        {
          /* if weve reached min power go to low power state */
          _nextStallState = StallState::LOW_POWER;
        }
        else
        {
          /*  
              if we succefully healed but are staying in elevated power
              then we need to clear healing counter
          */
         _healingCounter = 0;
        }
      }
      else if(status == RetStatus::LIMIT_REACHED)
      {
        /* if weve reached min power go to low power state */
        _nextStallState = StallState::LOW_POWER;
      }
      else
      {
        /*  failed command */
        _exitStateCount++;
        if(_exitStateCount < MaxExitStateCount)
        {
          /* nothing much to do, try again next cycle */
        }
        else
        {
          _nextStallState = StallState::SHUTDOWN;
        }
      }
    }
  }
}



void DrumAgitatorStepper::stallSMHighPower(void)
{
  if(enteringStallState())
  {
    g_sysMon->printf( MsgType::INFO, "DrumAgStallSM: HIGH_POWER\r");

    /* reset consecutive stall count */
    _possibleStallsCount = 0;

    /* set healing counter   */
    _healingCounter = 0;

    /* reset exit state counter */
    _exitStateCount = 0;
  }

  /*  in high power every 5 seconds we check for confirmed stalls */
  if( (_motor_driver->getMicros() - _highPowerTs) >= HighPowerPeriodicTimeoutUs)
  {
    if( (_confirmedStallCount - _countSinceLastTs) >= _maxConfirmedStallCount)
    {
      /*  
        if we have seen x amount of confirmed stalls in x amount of time
        we go to shutdown
      */
      _nextStallState = StallState::SHUTDOWN;
    }
    else
    {
      /* we cleared this time */
    }

    /*  reset timestamp */
    _highPowerTs = _motor_driver->getMicros();

    /* grab the stall count for this timestamp  */
    _countSinceLastTs = _confirmedStallCount;
  }
  else
  {
    /* timeout not reached, do nothing */
  }

  if(_nextStallState != StallState::SHUTDOWN)
  {
    if(_motDrvrStatus.latchedStallDetected)
    {
      /* stall continues, clear stall free cycles, check for state timeout */
      _possibleStallsCount++;
      if(_possibleStallsCount > MaxPossibleStallCount)
      {
        /* increment confirmed stall counts */
        _confirmedStallCount++;
        if( flipDirection() == RetStatus::OK)
        {
          _nextStallState = StallState::REVERSE_HIGH_POWER;
        }
        else
        {
          /* failed to exit state */
          _exitStateCount++;
          if(_exitStateCount < MaxExitStateCount)
          {
            /* do nothing, try next cycle */
          }
          else
          {
            /* go to shutdown */
            _nextStallState = StallState::SHUTDOWN;
          }
        }
      }
    }
    else
    {
      /* set event to pass or fail depending on status of stall */
      g_sysMon->event( MsgType::AST, EventID::DrumAgMotorStall, SysMonResult::Pass, 0 );

      _possibleStallsCount = 0;

      /* add a healing counter in here  */
      _healingCounter++;
      if(_healingCounter >= HealingCounterCycleCount)
      {
        /* ready to de-escalate power */
        RetStatus status = lowerPower();

        if(status == RetStatus::OK)
        {
          /* print lower power percentage */
          g_sysMon->printf("DrumAgStallSM: powerPercent = %i\n", _newPowerPercent);
          
          /*  no longer at high power ,go to elevated power*/
          _nextStallState = StallState::ELEVATED_POWER;
        }
        else if(status == RetStatus::LIMIT_REACHED)
        {
          /* print lower power percentage */
          g_sysMon->printf("DrumAgStallSM: powerPercent = %i\n", _newPowerPercent);
          
          /*  no longer at high power ,go to low power*/
          _nextStallState = StallState::LOW_POWER;
        }
        else
        {
          /*  failed command */
          _exitStateCount++;
          if(_exitStateCount < MaxExitStateCount)
          {
            /* nothing much to do, try again next cycle */
          }
          else
          {
            _nextStallState = StallState::SHUTDOWN;
          }
        }
      }
    }
  }
}

void DrumAgitatorStepper::stallSMReverseHighPower(void)
{
  if(enteringStallState())
  {
    g_sysMon->printf( MsgType::INFO, "DrumAgStallSM: REVERSE_HIGH_POWER\r");

    /* reset exit state count */
    _exitStateCount = 0;

    /* get timestamp for high power reverse  */
    _stateTimestamp = _motor_driver->getMicros();
  }

  /* just stay in here for half second regardless of stall status */
  if( (_motor_driver->getMicros() - _stateTimestamp) > ReverseTimeoutUs)
  {
    if( flipDirection() == RetStatus::OK)
    {
      /* go to regular high power */
      _nextStallState = StallState::HIGH_POWER;
    }
    else
    {
      /* failed to exit state */
      _exitStateCount++;
      if(_exitStateCount < MaxExitStateCount)
      {
        /* reset timestamp and try again later */
        _stateTimestamp = _motor_driver->getMicros();
      }
      else
      {
        /* go to shutdown */
        _nextStallState = StallState::SHUTDOWN;
      }
    }
  }
}

void DrumAgitatorStepper::stallSMShutdown(void)
{
  if(enteringStallState())
  {
    g_sysMon->printf( MsgType::INFO, "DrumAgStallSM: SHUTDOWN\r");
  }
  /* set event to pass or fail depending on status of stall */
  g_sysMon->event( MsgType::AST, EventID::DrumAgMotorStall, SysMonResult::Fail, 0 );
}


void DrumAgitatorStepper::stallStateMachine(void)
{
  if(motorActive())
  { 
    /* handle state transitions */
    stallStateTransition();
    
    switch(_stallState)
    {
      case StallState::INIT:
      {
        stallSMInit();
        break;
      }
      case StallState::LOW_POWER:
      {
        stallSMLowPower();
        break;
      }
      case StallState::ELEVATED_POWER:
      {
        stallSMElevatedPower();
        break;
      }
      case StallState::HIGH_POWER:
      {
        stallSMHighPower();
        break;
      }
      case StallState::REVERSE_HIGH_POWER:
      {
        stallSMReverseHighPower();
        break;
      }
      case StallState::SHUTDOWN:
      {
        stallSMShutdown();
        break;
      }
      default:
      {
        if(enteringStallState())
        {
          g_sysMon->printf( MsgType::INFO, "DrumAgStallSM: default\r");
        }

        /* we should never end up here , go to shutdown if so*/
        _nextStallState = StallState::SHUTDOWN;
        break;
      }
    }
  }
  else
  {
    resetStallState();
  }
}


/*******************************************************************************
 * PUBLIC FUNCTIONS
 *******************************************************************************/
