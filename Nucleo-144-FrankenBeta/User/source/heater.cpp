/**
 *******************************************************************************
 * @file    heater.cpp
 * @author  Hugo Quiroz
 * @date    2026-02-25 04:13:05
 * @brief   
 *******************************************************************************
 */

/*******************************************************************************
 * INCLUDES
*******************************************************************************/
#include "heater.hpp"
#include "systemMonitor.h"

/*******************************************************************************
 * EXTERN VARIABLES
 *******************************************************************************/

/*******************************************************************************
 * PRIVATE MACROS AND DEFINES
 *******************************************************************************/
#define EXTRA_LOG(enable, ...)            \
do                                        \
{                                         \
    if(enable)                            \
    {                                     \
        g_sysMon->printf(__VA_ARGS__);    \
    }                                     \
} while(0)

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
 * PUBLIC FUNCTIONS
 *******************************************************************************/
Heater::Heater(SwPwm & heaterSSRPWM, AcVoltage & acVoltage, HighVoltage & highVoltage) : _heaterSSRPwm(heaterSSRPWM), _acVoltage(acVoltage), _highVoltage(highVoltage)
{
    // constructor implementation
    float tempCurrentBoundary = _acVoltage.getIrmsMax();
    maxHeaterCurrent = tempCurrentBoundary + (tempCurrentBoundary * currentReadingErrorPercent);
    tempCurrentBoundary = _acVoltage.getIrmsMin();
    /*
        Min Heater Current is being hardcoded since this needs further investigation as to where is
        a reasonable boundary for a degraded/healthy heater.
    */
    minHeaterCurrent = 12.0f;
    _heaterZeroCurrentThreshold = 2.0f;
}

Heater::~Heater()
{
    // destructor implementation
}

void Heater::pollTask()
{
    /* update heater status */
    updateHeaterStatus();

    /* ensure heater expected and actual state match */
    checkHeaterStateValid();
}

bool Heater::toggleHeaterLogs()
{
    _heaterLogsEnabled = !_heaterLogsEnabled;
    return _heaterLogsEnabled;
}

bool Heater::setHeaterState(HeaterState desiredState)
{
    bool retVal = false;

    if(desiredState == HeaterState::On)
    {
        /* we need to set expected state here */
        _expectedHeaterState = desiredState;

        if(_highVoltage.heaterPowerEnable(true))
        {
            /* enable SSR PWM */
            _heaterSSRPwm.enablePWM();

            EXTRA_LOG(_heaterLogsEnabled, "Heater set to ON\r");

            /* return succesfully requested state */
            retVal = true;
        }
        else
        {
            /* heater enabling failed */
        }
    }
    else if(desiredState == HeaterState::Off)
    {
        /* if setting heater power success, change expected state */
        _expectedHeaterState = desiredState;

        /* disable pwm here, no need to toggle SSR if relay is turned off */
        _heaterSSRPwm.disablePWM();

        if(_highVoltage.heaterPowerEnable(false))
        {
            EXTRA_LOG(_heaterLogsEnabled, "Heater set to OFF\r");

            /* return succesfully requested state */
            retVal = true;
        }
        else
        {
            /* heater disabling failed */
        }
    }
    else
    {
        /* for any other desired state, we are not going to attempt to set the heater to that state, return false */
    }

    if(retVal == false)
    {
        EXTRA_LOG(_heaterLogsEnabled, "Heater setting failed\r");
    }

    return retVal;
}



/*******************************************************************************
 * PROTECTED FUNCTIONS
 *******************************************************************************/

/*******************************************************************************
 * PRIVATE FUNCTIONS
 *******************************************************************************/

 bool Heater::isInterlockTripped(void)
{
    return _highVoltage.isInterlockBroken();
}

bool Heater::isHeaterTransitioningState(void)
{
    return _highVoltage.performingStateChangeSequence();
}

void Heater::updateHeaterStatus()
{
    /*
        update previous heater state with actual before updating with newest state
    */
    _prevActualHeaterState = _actualHeaterState;

    /* periodically check the status of Vrms and Irms, */
    _heaterCurrent = _acVoltage.acInputCurrent();

    if(isHeaterTransitioningState())
    {
        _actualHeaterState = HeaterState::Transition;
    }
    else if(isInterlockTripped())
    {
        /* if interlock is returning tripped value */
        _actualHeaterState = HeaterState::InterlockTripped;
    }
    else if( (_heaterCurrent <= maxHeaterCurrent)
       && (_heaterCurrent >= minHeaterCurrent )  ) 
    {
        /* heater current draw within boundary when on, constituted as on   */
        _actualHeaterState = HeaterState::On;
    }
    else if(    (_heaterCurrent > _heaterZeroCurrentThreshold)
                && (_heaterCurrent < minHeaterCurrent) )
    {
        /* heater current is larger than zero boundary but not within the expected current draw boundary when on, probably not good, heater likely has some degradation in wire */
        _actualHeaterState = HeaterState::Degraded;
    }
    else if(_heaterCurrent > maxHeaterCurrent)
    {
        /* heater curent is much larger than expected current, also very bad, likely a short somewhere */
        _actualHeaterState = HeaterState::Shorted;
    }
    else
    {
        /* there is no other expected heater state */
        _actualHeaterState = HeaterState::Off;
    }
    
    if(isHeaterEnteringState())
    {   
        EXTRA_LOG(_heaterLogsEnabled, "Heater state changed from %s to %s, current: %f\r", HeaterStateStrings[static_cast<int>(_prevActualHeaterState)], HeaterStateStrings[static_cast<int>(_actualHeaterState)], _heaterCurrent);   
    }
}


void Heater::checkHeaterStateValid(void)
{

    if(_expectedHeaterState == HeaterState::On)
    {
        if(_prevExpectedHeaterState != HeaterState::On)
        {
            _prevExpectedHeaterState = HeaterState::On;
            _firstCheckSinceExpectedOnEntry = true;
        }
        expectedHeaterOnStateActions();
    }
    else if(_expectedHeaterState == HeaterState::Off)
    {
        if(_prevExpectedHeaterState != HeaterState::Off)
        {
            _prevExpectedHeaterState = HeaterState::Off;
        }
        expectedHeaterOffStateActions();
    }
    else
    {
        /* the only expected states are On and Off */
        EXTRA_LOG(_heaterLogsEnabled, "Heater in unexpected expected state: %s\r", HeaterStateStrings[static_cast<int>(_expectedHeaterState)]);
    }
}

void Heater::expectedHeaterOnStateActions()
{
    if( _actualHeaterState == HeaterState::On )
    {
        if(isHeaterEnteringState() && _firstCheckSinceExpectedOnEntry)
        {
            /*
                if heater just entered the ON state and we have verified that heater is
                actually on based on current measurements, we can perform a Vrms measurement
                request. This will ONLY happen if actualHeater state is updated after the expected heater state....
            */
            performVrmsMeasurement();
            _firstCheckSinceExpectedOnEntry = false;
        }

        /* reset error counts if expected state matches actual state */
        resetErrorCounts();
    }
    else if( _actualHeaterState == HeaterState::Transition )
    {
       /* monitor if we are in transition too long as this is undesired */
      if(DelayTimer::time() - _htrUnexpectedState.timestamp >= _htrUnexpectedState.pollingFreq)
      {
          /* update time since last reading */
          _htrUnexpectedState.timestamp = DelayTimer::time();

          /* throw a warning message but it is unlikely that we will succeed a roast with the heater in an unexpected state */
          _htrUnexpectedState.errCount++;
          EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterUnexpectedStateWarn, errCount: %lu, current: %f\r", (unsigned long)_htrUnexpectedState.errCount, _heaterCurrent);
          g_sysMon->event( MsgType::AST, EventID::HeaterUnexpectedStateWarn, SysMonResult::Fail, 0);
      }
    }
    else if( _actualHeaterState == _htrInterlockTripped.state )
    {
        /*
            if we are in interlock tripped state but expected on,
            reset heater stuck-off error count, this is because the heater is not on
            due to interlocks
        */
        if (_htrStuckOff.errCount > 0
            && g_sysMon->isEventFailDetected(EventID::HeaterStuckOpenCrit, EventSeverity::AllMask) == false)
        {
            _htrStuckOff.errCount = 0;
            EXTRA_LOG(_heaterLogsEnabled, "Heater event PASS: HeaterStuckOpenCrit, errCount reset to: %lu, current: %f\r", (unsigned long)_htrStuckOff.errCount, _heaterCurrent);
            g_sysMon->event( MsgType::AST, EventID::HeaterStuckOpenCrit, SysMonResult::Pass, 0);
        }


        if( (DelayTimer::time() - _htrInterlockTripped.timestamp) >= _htrInterlockTripped.pollingFreq)
        {
            /*
                if interlock is tripped when heater is expected on, start counting as this should not
                last for too long.
            */
            _htrInterlockTripped.timestamp = DelayTimer::time();
            
            /* throw alarm but take no immediate action */
            _htrInterlockTripped.errCount++;
            EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterInterlockTrippedWarn, errCount: %lu, current: %f\r", (unsigned long)_htrInterlockTripped.errCount, _heaterCurrent);
            g_sysMon->event( MsgType::AST, EventID::HeaterInterlockTrippedWarn, SysMonResult::Fail, 0);
        }
        else
        {
            /* we have met the conditions for interlock tripped state but we have not met the timeout requirements */
        }
    }
    else if(    (_actualHeaterState == HeaterState::Off)
                && (_heaterSSRPwm.isSwitching() == false) )
    {
        /* 
            isSwitching == false indicates that SSR PWM duty is effectively off and so heater current might return 0 but 
            heater is technically on.
        */

        // if (_htrStuckOff.errCount > 0
        //     && g_sysMon->isEventFailDetected(EventID::HeaterStuckOpenCrit, EventSeverity::AllMask) == false)
        // {
        //     _htrStuckOff.errCount = 0;
        //     EXTRA_LOG(_heaterLogsEnabled, "Heater event PASS: HeaterStuckOpenCrit, errCount reset to: %lu, current: %f\r", (unsigned long)_htrStuckOff.errCount, _heaterCurrent);
        //     g_sysMon->event( MsgType::AST, EventID::HeaterStuckOpenCrit, SysMonResult::Pass, 0);
        // }
    }
    else if( _actualHeaterState == _htrStuckOff.state )
    {
        /* we are expected on but stuck off state  */

        if( (DelayTimer::time() - _htrStuckOff.timestamp) >= _htrStuckOff.pollingFreq)
        {
            /* heater is in stuck off state */

            /* update time since last reading */
            _htrStuckOff.timestamp = DelayTimer::time();

            // /* we have been unexpectedly off for too long, end preheat or send notification if in roast */
            // _htrStuckOff.errCount++;
            // EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterStuckOpenCrit, errCount: %lu, current: %f\r", (unsigned long)_htrStuckOff.errCount, _heaterCurrent);
            // g_sysMon->event( MsgType::AST, EventID::HeaterStuckOpenCrit, SysMonResult::Fail, 0);

            /* attempt to put heater in correct state */
            setHeaterState(HeaterState::On);
        }
        else
        {
            /* we have met the conditions for stuck off state but we have not met the timeout requirements */
        }
    }
    else if( _actualHeaterState == _htrDegraded.state )
    {
        if( (DelayTimer::time() - _htrDegraded.timestamp) >= _htrDegraded.pollingFreq) 
        {
            /* heater is in degraded state just count until a warning is warranted  */

            /* update time since last reading */
            _htrDegraded.timestamp = DelayTimer::time();

            /* throw a warning message but it is unlikely that we will succeed a roast with a degraded heater */
            _htrDegraded.errCount++;
            EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterDegradedWarn, errCount: %lu, current: %f\r", (unsigned long)_htrDegraded.errCount, _heaterCurrent);
            g_sysMon->event( MsgType::AST, EventID::HeaterDegradedWarn, SysMonResult::Fail, 0);
        }
        else
        {
            /* we have met the conditions for degraded state but we have not met the timeout requirements */
        }
    }
    else if( _actualHeaterState == _htrShorted.state )
    {
        if( (DelayTimer::time() - _htrShorted.timestamp) >= _htrShorted.pollingFreq)
        {
            /* heater is in shorted state */

            /* update time since last reading */
            _htrShorted.timestamp = DelayTimer::time();

            /* throw error flag that should abort roast as well */
            _htrShorted.errCount++;
            EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterShortedCrit, errCount: %lu, current: %f\r", (unsigned long)_htrShorted.errCount, _heaterCurrent);
            g_sysMon->event( MsgType::AST, EventID::HeaterShortedCrit, SysMonResult::Fail, 0);

            /* 
                shut down heater to prevent damage to the system if the expected state is updated
                we will exit this case but if it does not we will stay in this case and 
                increment the counter until an event flag is raised.
            */
            setHeaterState(HeaterState::Off);
        }
        else
        {
            /* we have met the conditions for shorted state but we have not met the timeout requirements */
        }
    }
    else
    {
      /*
            Heater is in an unexpected state, this should never happen but if so send notification.
        */
        if(DelayTimer::time() - _htrUnexpectedState.timestamp >= _htrUnexpectedState.pollingFreq)
        {
            /* update time since last reading */
            _htrUnexpectedState.timestamp = DelayTimer::time();

            /* throw a warning message but it is unlikely that we will succeed a roast with the heater in an unexpected state */
            _htrUnexpectedState.errCount++;
            EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterUnexpectedStateWarn, errCount: %lu, current: %f\r", (unsigned long)_htrUnexpectedState.errCount, _heaterCurrent);
            g_sysMon->event( MsgType::AST, EventID::HeaterUnexpectedStateWarn, SysMonResult::Fail, 0);
        }
    }

}

void Heater::expectedHeaterOffStateActions()
{

    if( _actualHeaterState == HeaterState::Off )
    {
        /* if actual heater state matches expected state, reset error counts for expected off states */
        resetErrorCounts();
    }
    else if( _actualHeaterState == HeaterState::Transition )
    {
       /* we do however want to monitor this state and if we're in here too long we should also flag that */
      if(DelayTimer::time() - _htrUnexpectedState.timestamp >= _htrUnexpectedState.pollingFreq)
      {
          /* update time since last reading */
          _htrUnexpectedState.timestamp = DelayTimer::time();

          /* throw a warning message but it is unlikely that we will succeed a roast with the heater in an unexpected state */
          _htrUnexpectedState.errCount++;
          EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterUnexpectedStateWarn, errCount: %lu, current: %f\r", (unsigned long)_htrUnexpectedState.errCount, _heaterCurrent);
          g_sysMon->event( MsgType::AST, EventID::HeaterUnexpectedStateWarn, SysMonResult::Fail, 0);
      }
    }
    else if( _actualHeaterState == _htrStuckOn.state 
        || _actualHeaterState == _htrDegraded.state 
        || _actualHeaterState == _htrShorted.state)
    {
        if( (DelayTimer::time() - _htrStuckOn.timestamp) >= _htrStuckOn.pollingFreq)
        {
            /*
                All 3 scenarios (StuckOn, Degraded, Shorted) are treated the same for heater stuck-on state.
                Other than trying to turn the heater off, there is not much else we can do except block roast.
                This state might also arise if ISENSE is missing or faulty, but we also want to block roasting 
                in this case.
            */
            /* update time since last reading */
            _htrStuckOn.timestamp = DelayTimer::time();

            /*
                heater is on when it should be off, this is unlikely to happen but if it does it
                might be due to a welded relay or SSR failing shorted.
            */
            _htrStuckOn.errCount++;
            EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterStuckClosedCrit, errCount: %lu, current: %f\r", (unsigned long)_htrStuckOn.errCount, _heaterCurrent);
            g_sysMon->event( MsgType::AST, EventID::HeaterStuckClosedCrit, SysMonResult::Fail, 0);
            
            /* not going to perform any actions but attempt to put heater in correct state */
            setHeaterState(HeaterState::Off);
        }
        else
        {
            /* we have met the conditions for stuck on state but we have not met the timeout requirements */
        }
    }
    else if( _actualHeaterState == _htrInterlockTripped.state )
    {
        if( (DelayTimer::time() - _htrInterlockTripped.timestamp) >= _htrInterlockTripped.pollingFreq)
        {
            /* 
                if interlock is tripped when heater is expected off this is pretty 
                inconsequential since we are expected to be off anyway but we will notify
                after some time.
            */
            /* update time since last reading */
            _htrInterlockTripped.timestamp = DelayTimer::time();
            
            /* throw alarm but take no immediate action */
            _htrInterlockTripped.errCount++;
            EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterInterlockTrippedWarn, errCount: %lu, current: %f\r", (unsigned long)_htrInterlockTripped.errCount, _heaterCurrent);
            g_sysMon->event( MsgType::AST, EventID::HeaterInterlockTrippedWarn, SysMonResult::Fail, 0);
        }
        else
        {
            /* we have met the conditions for interlock tripped state but we have not met the timeout requirements */
        }
    }
    else
    {
        /*
            Heater is in an unexpected state, this should never happen but if so send notification.
        */
        if(DelayTimer::time() - _htrUnexpectedState.timestamp >= _htrUnexpectedState.pollingFreq)
        {
            /* update time since last reading */
            _htrUnexpectedState.timestamp = DelayTimer::time();

            /* throw a warning message but it is unlikely that we will succeed a roast with the heater in an unexpected state */
            _htrUnexpectedState.errCount++;
            EXTRA_LOG(_heaterLogsEnabled, "Heater event FAIL: HeaterUnexpectedStateWarn, errCount: %lu, current: %f\r", (unsigned long)_htrUnexpectedState.errCount, _heaterCurrent);
            g_sysMon->event( MsgType::AST, EventID::HeaterUnexpectedStateWarn, SysMonResult::Fail, 0);
        }
    }
}

void Heater::resetErrorCounts(void)
{
    /* if we are not in an unexpected state all events should be marked as passed */
    if (_htrStuckOn.errCount > 0
        && g_sysMon->isEventFailDetected(EventID::HeaterStuckClosedCrit, EventSeverity::AllMask) == false)
    {
        /* Heater Stuck On is a critical error, can only be cleared manually unless it has 
           not reached alarm threshold yet */
        _htrStuckOn.errCount = 0;
        g_sysMon->event(MsgType::AST, EventID::HeaterStuckClosedCrit, SysMonResult::Pass, 0);
        EXTRA_LOG(_heaterLogsEnabled,
                  "Heater event PASS: HeaterStuckClosedCrit, errCount reset to: %lu, current: %f\r",
                  (unsigned long)_htrStuckOn.errCount, _heaterCurrent);

    }
    if (_htrShorted.errCount > 0 
        && g_sysMon->isEventFailDetected(EventID::HeaterShortedCrit, EventSeverity::AllMask) == false)
    {
        /* Heater Shorted is a critical error, can only be cleared manually unless it has 
         not reached alarm threshold yet */
        _htrShorted.errCount = 0;
        g_sysMon->event(MsgType::AST, EventID::HeaterShortedCrit, SysMonResult::Pass, 0);
        EXTRA_LOG(_heaterLogsEnabled,
                  "Heater event PASS: HeaterShortedCrit, errCount reset to: %lu, current: %f\r",
                  (unsigned long)_htrShorted.errCount, _heaterCurrent);
    }
    if (_htrStuckOff.errCount > 0
        && g_sysMon->isEventFailDetected(EventID::HeaterStuckOpenCrit, EventSeverity::AllMask) == false)
    {
        /* Heater Stuck Off is a critical error, can only be cleared manually unless it has 
           not reached alarm threshold yet */
        _htrStuckOff.errCount = 0;
        g_sysMon->event(MsgType::AST, EventID::HeaterStuckOpenCrit, SysMonResult::Pass, 0);
        EXTRA_LOG(_heaterLogsEnabled,
                  "Heater event PASS: HeaterStuckOpenCrit, errCount reset to: %lu, current: %f\r",
                  (unsigned long)_htrStuckOff.errCount, _heaterCurrent);
    }

    if (_htrUnexpectedState.errCount > 0
        || g_sysMon->isEventFailDetected(EventID::HeaterUnexpectedStateWarn, EventSeverity::AllMask))
    {
        _htrUnexpectedState.errCount = 0;
        EXTRA_LOG(_heaterLogsEnabled,
                  "Heater event PASS: HeaterUnexpectedStateWarn, errCount reset to: %lu, current: %f\r",
                  (unsigned long)_htrUnexpectedState.errCount, _heaterCurrent);
        g_sysMon->event(MsgType::AST, EventID::HeaterUnexpectedStateWarn, SysMonResult::Pass, 0);
    }
    if (_htrInterlockTripped.errCount > 0
        || g_sysMon->isEventFailDetected(EventID::HeaterInterlockTrippedWarn, EventSeverity::AllMask))
    {
        _htrInterlockTripped.errCount = 0;
        EXTRA_LOG(_heaterLogsEnabled,
                  "Heater event PASS: HeaterInterlockTrippedWarn, errCount reset to: %lu, current: %f\r",
                  (unsigned long)_htrInterlockTripped.errCount, _heaterCurrent);
        g_sysMon->event(MsgType::AST, EventID::HeaterInterlockTrippedWarn, SysMonResult::Pass, 0);
    }
    if (_htrDegraded.errCount > 0
        || g_sysMon->isEventFailDetected(EventID::HeaterDegradedWarn, EventSeverity::AllMask))
    {
        _htrDegraded.errCount = 0;
        EXTRA_LOG(_heaterLogsEnabled, "Heater event PASS: HeaterDegradedWarn, errCount reset to: %lu, current: %f\r",
                  (unsigned long)_htrDegraded.errCount, _heaterCurrent);
        g_sysMon->event(MsgType::AST, EventID::HeaterDegradedWarn, SysMonResult::Pass, 0);
    }
}

bool Heater::isHeaterEnteringState()
{
    bool isEnteringState = false;

    /* check if we just transitioned to a new state */
    if(_actualHeaterState != _prevActualHeaterState)
    {
        isEnteringState = true;
    }

    return isEnteringState;
}

void Heater::performVrmsMeasurement()
{
    _acVoltage.performVrmsMeasurement();
}