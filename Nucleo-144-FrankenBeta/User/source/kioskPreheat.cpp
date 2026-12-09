// ---------------------------------------------------------------------------
// kioskPreheat.cpp
//
// Preheat functions, segregating tasks
//
// Created: 2022-02-05
// ---------------------------------------------------------------------------

/* Includes ------------------------------------------------------------------*/
#include <cstring>
#include "kiosk.h"

void
Kiosk::phStartHeat()
{
  if (_roastLimiter->tempC() > (_roaster->preheatTarget() - Units::deltaFtoC(50)) ){
    _preheatOffset = 0;
    _drumNegativeMargin = Units::deltaFtoC(5);
  }
  // Set to our target
  _roastLimiter->setTarget(_preheatTarget );

  g_sysMon->printf("Heating roaster: target %dF, control %dF\r", 
      Units::degCtoF(_preheatTarget), Units::degCtoF(_roastLimiter->tempC()));
  _roastLimiter->outOffset(Constants::roastLimiterPreheatOutOffset(Config::id()) );

  // Use the minimum temperature as a default so we get the aux heater started before
  // we get the final roast temperature, and we aren't off in panel test!
  _inletPID->setTarget(Units::degFtoC( Constants::tempMinAuxF(Config::id()) ));
  if( LogInletSettings & _testMode )
  {
    g_sysMon->printf( MsgType::INFO, "4-InletPID->setTarget(%5.1fF)\r", (Units::degFtoC( Constants::tempMinAuxF(Config::id()) )) );
  }
  _inletPID->setEnable( true
    );

  _inletPID->setMaxDutyCycle( Constants::auxMaxPreheatPWM(Config::id()) );
  if( LogInletSettings & _testMode )
  {
    g_sysMon->printf( MsgType::INFO, "5-InletPID->setMaxDutyCycle(%d)\r", Constants::auxMaxPreheatPWM(Config::id()) );
  }
  // start heating and make _heatingTick non-zero to save state that we are heating
}

void
Kiosk::phStartCool()
{
  // If we are not yet heating and not yet _preCooling, check if we should
  _preCooling = true;
  _preCoolNeeded = true;

  // We need to cool, but if beans in cooler, we can't do the best job
  // With or without beans in the cooler, must provide outward indication 
  //  that something is happening.

  if( not beansInCooler() ){
    // with a clear bean cooler
    // Gotta' cool the drum!
    _mainBlower->setSpeed( _options->PH_VFD_MAX_FREQ(), false );
    // _beanDrop->execOK(BeanGate::OPEN); // RFW634 don't open beanDrop
    if( Constants::negativePressureBlower(Config::id()) ){
      _coolerBlower->setState(Motor::Fast);
    }else{
      _coolerBlower->setState(Motor::Idle);
    }
    // Open the bypass
    _bypass->goToPosition(_bypass->openPos());
  }
}
void
Kiosk::phStopCool()
{
  // Stop the cooling!
  _beanDrop->execOK(BeanGate::CLOSE);
  _mainBlower->setSpeed( _options->PH_VFD_MIN_FREQ(), false );
  if( unlimitedPreheatTime() ){
     _coolerBlower->setSpeed(1000);
  }else{
     _coolerBlower->setState(Motor::Idle);
  }
  _preCooling = false;
}

void
Kiosk::phDone()
{
  _roastRequestPending  = false;
  _forceRoastEntry      = false;
  _roastReady           = StStageOneReady;
}
