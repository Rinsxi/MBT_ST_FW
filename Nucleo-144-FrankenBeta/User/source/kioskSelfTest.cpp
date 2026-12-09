// ---------------------------------------------------------------------------
// kioskSelfTest
//
// Description: Self tests that require kiosk context
//
// Copyright 2022 Bellwether Coffee
// Author:   Bill Fox
//
// Created: 13-May-20220
// ---------------------------------------------------------------------------

#include "kiosk.h"
#include "errorHandler.h"
#include "options.h"

//
// ASTbypassTemperature()
//
// Use the difference between the inlet & bypass exit temperatures to determine
// if the bypass is working
//
void
Kiosk::ASTbypassTemperature()
{
  // Only perform this test when in preheat
  // if( Kiosk::ST_PREHEAT == state()
  //     && 15 < _stateTick
  //     && Units::within
  //     (
  //       _bypass->target()
  //       , _bypass->closedPos() - 100
  //       , _bypass->closedPos() + 100
  //     )
  //   )
  // {
  //   float inletTempC, bypassExitTempC;
  //   bool fail = (TempSensor::SUCCESS == _tempSensor[TempSensor::TEMP_INLET]->getFValue( inletTempC ) )
  //       && ( TempSensor::SUCCESS == _tempSensor[TempSensor::TEMP_BYPASS_EXIT]->getFValue( bypassExitTempC ) )
  //       && (bypassExitTempC > (inletTempC + Units::degFtoC( 25 ) )  //needs to be delta not degFtoC
  //       && ( _roastReady != StStageTwoReady ) //ignore during StageTwo and first part of preheat, door slams closed and there is a temperature delay. RFW-274                        
  //       && ( (_currentState == ST_PREHEAT) ? (_stateTick > Constants::bypassTempSettleS(Config::id())) : true )
  //       && (not testModeActive( BypassDebugMode ) )
  //       );
  //   g_sysMon->event( MsgType::AST, EventID::BypassStuck, fail, Units::fDegCtoF(inletTempC) );
  // }
}

// Sometimes the front temperature sensor gets damaged and does not report the
// correct temperature. Worst case it reports low causing the controller to
// overheat the beans, which can result in a number of issues. See RFW-198.
// Action take depends on roaster state - see Kiosk::doMonitorActionEvents(
void
Kiosk::ASTFrontTempSensor() {

  switch (state()) {
    case Kiosk::ST_PREHEAT:
      {

        // read valid temperatures
        float beanFrontTempC{0.0};
        float drumBottomTempC{0.0};
        bool readError{false};
        // don't emit TC errors here - let V2TempSensor AST check bad TC connection
        // just use as a guard to not base this AST on false TC values
        if (TempSensor::SUCCESS != _tempSensor[TempSensor::TEMP_FRONT_BEAN_PROBE]->getFValue(beanFrontTempC)) {
          readError = true;
        }
        if (TempSensor::SUCCESS !=_tempSensor[TempSensor::TEMP_DRUM_SKIN_BOTTOM]->getFValue(drumBottomTempC)) {
          readError = true;
        }

        // excessive drum bottom temp. Ignore first part of preheat in case drum is hotter than TC Initially
        if ((drumBottomTempC > beanFrontTempC) 
          && not readError
          && (StStageOneReady != _roastReady)
          ) 
        {
          g_sysMon->event( MsgType::AST, EventID::BeanFrontProbePreheat, true, Units::fDegCtoF(beanFrontTempC) );
        }
      }
      break;
    default:
      break;
  }

  if( Kiosk::ST_ROAST == _currentState
    && Constants::beanFrontTempASTDelayS(Config::id()) < _stateTick 
    && Constants::beanFrontTempASTRoastErrLimit(Config::id()) < std::abs( _roastLimiter->getTarget() - _roastLimiter->tempC() )
    && (_beansInDrumConfirmed) //ensure we actually have beans in the drum, RFW-449
    && not _roastSuspended // Ensure we aren't simply beyond the end of the profile
    )
  {
    g_sysMon->event( MsgType::AST, EventID::BeanFrontProbeProfile, true, 
      Units::fDeltaCtoF(_roastLimiter->getTarget() - _roastLimiter->tempC()) );
  }
}

void
Kiosk::ASTbldcDrivers()
{


}

void
Kiosk::ASTpreheat()
{
  if( Kiosk::ST_PREHEAT == _currentState ){

    
    /* A hot drum on a manual roast-to-cool was latching this alarm and
       shutting the drum down, which left the Blu exit closed. */
    static bool clearedPreheatOverheat = false;
    if( !clearedPreheatOverheat ){
      g_sysMon->clearEventUnconditional(EventID::PreheatOverheat);
      clearedPreheatOverheat = true;
    }
    // g_sysMon->event( MsgType::AST, EventID::MainBlowerVFD,    not _mainBlower->isMotorHealthy(), 0 );

    // clear bean cooling alarms if active
    g_sysMon->clearEvent(EventID::BeanCoolingWarning1);
    g_sysMon->clearEvent(EventID::BeanCoolingWarning2);

    // clear tray present alarm if tray is replaced during preheat
    if( _tray->getStatus() == CoolingTray::Present ){
      g_sysMon->event( MsgType::AST, EventID::TrayNotPresent , false ,  0 );
    }
    bool const genericHold = _genericPreheat || not _roaster->roastCurveValid();
    int const timeoutS = genericHold
        ? Constants::genericPreheatTimeout_s(Config::id())
        : Constants::preheatTimeoutMax_s(Config::id());
    _preheatTimeoutDownS = unlimitedPreheatTime() ? 0 : (timeoutS - _stateTick);
    if( _preheatTimeoutDownS < 0 )
    {
      _preheatTimeoutDownS = 0;
    }

    if( genericHold )
    {
      bool const failTimeout = not unlimitedPreheatTime()
            && ( _preheatTimeoutDownS <= 0 );
      g_sysMon->event( MsgType::AST, EventID::PreheatTimeoutMax,  failTimeout, 0 );
    }

    if(roastReady()){
      g_sysMon->event( MsgType::AST, EventID::RoastCurve,       not _roaster->roastCurveValid(),          0 );
      g_sysMon->event( MsgType::AST, EventID::Hopper,           not _beanLoad->hopperPresent(),           0 );
      g_sysMon->event( MsgType::AST, EventID::BeanConfirmation, (not _beanLoad->beansConfirmedInHopper()) 
                                                             && ( _beanLoad->hopperPresent()),            0 );
      g_sysMon->event( MsgType::AST, EventID::UnlimitedPreheat, unlimitedPreheatTime(),                   0 );

      if( not genericHold )
      {
        _preheatTimeoutDownS = unlimitedPreheatTime() ? 0 : (Constants::preheatTimeout_s(Config::id()) - (_stateTick - _stateTickAtRoastReady));
      }
      
      // Tray full status check should always return false since that is a condition for entering roast ready
      // this check goes here to clear the alarm condition
      // Hot test never drops beans into the tray, so neither a full tray nor
      // a missing tray should block it. Report both clear while hot test is
      // active. Regular roasts still block, and the tray status itself is
      // left alone for the next regular roast.
      bool const hotTestMode    = 0 != (Kiosk::RoasterHotTest & _testMode);
      bool const trayFull       = ( _tray->getStatus() == CoolingTray::PresentFull )
                                  && not hotTestMode;
      bool const trayNotPresent = ( _tray->getStatus() == CoolingTray::NotPresent )
                                  && not hotTestMode;

      g_sysMon->event( MsgType::AST, EventID::TrayNotPresent , trayNotPresent,  0 );
      g_sysMon->event( MsgType::AST, EventID::TrayFull, trayFull,  0 );

      // Timeout
      // failTimeout = not unlimitedPreheatTime()
      //       && ( _preheatTimeoutDownS <= 0 );
      // g_sysMon->event( MsgType::AST, EventID::PreheatTimeout, failTimeout, 0 );
    }

    if( preheatStatus() == Kiosk::TrayProblem )
    {
      // trayfull status only occurs if the system is in roast ready and the tray is full
      g_sysMon->event( MsgType::AST, EventID::TrayNotPresent , _tray->getStatus() == CoolingTray::NotPresent,  0 );
      g_sysMon->event( MsgType::AST, EventID::TrayFull       , _tray->getStatus() == CoolingTray::PresentFull,  0 );
    }
  }
}

void
Kiosk::ASTbeanLocation()
{
  bool fail = false;

  // Raise alarm if a significant temperature drop was not observed.
  if( Kiosk::ST_ROAST == _currentState
    && (not _beansInDrumConfirmed)
    && Constants::drumEmptyAlarmTickS(Config::id()) == _stateTick
    )
  {
    // if( !(Kiosk::RoasterHotTest & _testMode )){
    //     g_sysMon->event( MsgType::AST, EventID::DrumEmpty, SysMonResult::Fail ,Units::deltaCtoF(_beanFrFallingDiffC) );
    //     _beanLoad->setBeanHopperStatusUnknown(true); // in case ball valve is stuck, declare hopper fill status unknown
    // }
  }

  // wait until we are in coolState and all the beans have dropped into the tray
  if( Kiosk::ST_COOL == state() 
    && Constants::BeanDropCloseTimeUpS(Config::id())  == _coolTickUpS 
    && not g_sysMon->isEventFailDetected( EventID::BnCoolrTC,  EventSeverity::AllMask )
    && Constants::beanDropTemperatureSensor(Config::id())
    && not g_sysMon->isEventFailDetected( EventID::DrumEmpty,  EventSeverity::AllMask )
    && Constants::BeanDropHotBeansMinS(Config::id()) < _actualRoastDuration 
    )
  {
    float currentCoolTempC;
    _tempSensor[TempSensor::TEMP_BEAN_COOLER]->getFValue(currentCoolTempC);
    fail = currentCoolTempC <= Units::degFtoC(Constants::beanCoolerFullTempF(Config::id()));
    
    // RFW-667 don't rely on AST to declare that the tray has been filled, set expected tray filled state in coolBeans
    // and check for error here
    // if( Config::pyra() && not fail){
    //   _tray->fill();
    // }
    if( fail ){
      _tray->empty();
    }
    g_sysMon->event( MsgType::AST, EventID::CoolerEmpty, fail , Units::degCtoF(currentCoolTempC) );
  }
}

// Raise maintenance alarms only when maintenance is not recommended
void
Kiosk::ASTmaintenance()
{
  // Tray_Not_Present is RoastBlocked | CoolBlocked, so during a hot test a
  // missing tray would both reject the roast command and suspend the roast
  // termination. Hot test drops no beans, so report it clear.
  bool trayFail =  ( _tray->getStatus() == CoolingTray::NotPresent )
                   && !(Kiosk::RoasterHotTest & _testMode);

  // preheat, roast, or cool states
  if( this->activeState() )
  {
    if( _currentState != Kiosk::ST_PREHEAT ){
      // let preheat AST manage tray not present for preheat state
      g_sysMon->event( MsgType::AST, EventID::TrayNotPresent,trayFail,        0     );
    }
  }
  else
  {
    //During ready, only clearing is allowed, not failing
    if( not trayFail){
      g_sysMon->event( MsgType::AST, EventID::TrayNotPresent, trayFail,     0     );
    }
  }
}
