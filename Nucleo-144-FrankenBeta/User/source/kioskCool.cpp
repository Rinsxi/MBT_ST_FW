// --------------------------------------------------------------------------
//  kioskCool.cpp
//
//  Description: kiosk cool function that does not rely on being in ST_COOL
//
// --------------------------------------------------------------------------

#include <ctype.h>
#include "kiosk.h"
#include "nvStore.h"

bool
Kiosk::beansInCooler(){
  return _timerUntilExitingDownS > 0;
}

bool
Kiosk::roastDrumInUse(){
  return _roastDrumBusy;
}

int
Kiosk::appCoolTimer(){
  return 
    Units::max(
      _timerUntilExitingDownS
      + 25
      - Constants::BeanExitOpenDurationS(Config::id())
      , 0);
}

void
Kiosk::coolStart(){
  // This is the entry to cool state, just as if if it were a normal state. The cool state
  // only lasts a short time but launches Kiosk::coolBeans() function to do the work so the
  // state machine can continue to shutdown

  g_sysMon->printf("coolStart()\r");
  /* Drop a latched PreheatOverheat once so a manual roast-to-cool
     cannot keep the Blu exit closed. */
  static bool clearedPreheatOverheat = false;
  if( !clearedPreheatOverheat ){
    g_sysMon->clearEventUnconditional(EventID::PreheatOverheat);
    clearedPreheatOverheat = true;
  }

  if(false){
    _temperatureControlOff();

    _airController->setEnable(false);
  }

  // Careful here! As one equation the compiler barfed....
  _timerUntilExitingDownS = Constants::coolTransitionsDurationsS(Config::id());

  
  // check for user defined cool duration
  int32_t coolTimeS;
  if (_nvStore->read( NvStore::Int_fixedTimeCoolingSeconds, coolTimeS ) == NvError::Success && coolTimeS != 0){
    if(coolTimeS < Constants::minCoolingTime(Config::id())){
      _timerUntilExitingDownS += Constants::minCoolingTime(Config::id());
    }else {
      _timerUntilExitingDownS += coolTimeS;  
    }
  }
  else{
    _timerUntilExitingDownS +=  (_testMode & Constants::shortCoolerTest(Config::id()) ) ? 
      Constants::testModeDurationInTrayS(Config::id()) : Constants::durationInTrayS(Config::id()) ; 
  }

  _coolTickUpS = 0;  // this will start coolBeans()
  _updateCoolTimers = true;
  _beansCooled = false;

  _beanLoad->execOK(BeanGate::CLOSE);
  _beanDrop->coolTick(0);

  _mainBlower->setSpeed(Constants::COOL_ENTRY_MAIN_BLOWER_PWM(Config::id()), true);

  // Now that cooler blower is powered with heater power, must be sure it is on.
  _heater->setHeaterState( not Config::pyraHW() ? Heater::HeaterState::On : Heater::HeaterState::Off );

  g_sysMon->printf("Stats: Drop  RMSE =%6.2F%% MAE =%6.2F%%\r", 
      _statsDrop->rootMeanSquare(),
      _statsDrop->mean()
      );
  g_sysMon->printf("Stats: Roast RMSE =%6.2F%% MAE =%6.2F%%\r", 
      _statsRoast->rootMeanSquare(),
      _statsRoast->mean()
      );

  g_sysMon->printf("Stats: Main Blower Avg Effort = %6.2F\r", 
      _statsBlowerEffort->mean()
      );

  if(_statsBlowerEffort->mean() > 950){
    //95% blower effort, tune this value
    //
    g_sysMon->event( MsgType::AST, EventID::MainBlowerEffortWarning, SysMonResult::Fail , 0 );
  }

  _bypass->goToPosition( _bypass->closedPos() );

  // beans can still be in drum for either bean drop failure OR exhaust (cooler) blower failure
  _beansStillInDrum     = false; // We'll figure this out once we try to open the bean drop
  _beansInDrumConfirmed = false; // Reset confirmation

  _beansStayInCooler = false;

  // but first see if the exhaust blower is running
  _coolerBlowerFailCool = not _coolerBlower->isMotorHealthy();

  if(_testSync){
    _testSync->disable();
  }
}
//---------------------------------------------------------
// This is a partial description of the cooling process:
// - Close the bean Exit
// - Turn on the CoolerBlower
// - Start the cooler Agitator
// - Open the BeanDrop
// - Move the drum agitator for few cycles to make sure all the beans drop
// - Close the BeanDrop
// - Cool for [durationInTrayS] seconds
// - Stop the cooler agitator
// - Turn off th CoolerBlower
// - Open the beanExit
// - Close the beanExit

void
Kiosk::coolBeans()
{
  //Block performing any steps while running coolBeansInDrum
  if( _timerUntilExitingDownS < 0 || _beansStillInDrum){
    return;
  }
  //
  // Drop the beans from the drum to start the cooling process
  //  This uses the upcounter _coolTickUpS to time the actions
  //

  int timerUntilDoneExitingDownS = _timerUntilExitingDownS + 25;
  float currentCoolTemp;

  if( Constants::BeanDropOpenTimeUpS(Config::id())
      - 2  == _coolTickUpS ){
    _mainBlower->setSpeed( Constants::VFD_FREQ_BEAN_DROP(Config::id()), false);

    _coolerBlower->setState(Motor::Fast, true);

  }
  else if( Constants::BeanDropOpenTimeUpS(Config::id()) == _coolTickUpS ){
    if( not( testModeActive(CoolBeansInDrumTest))){
      _beanDrop->execOK(BeanGate::OPEN);
    
      // RFW-667 set tray to full when dumping beans 
      // ASTbeanlocation checks for success and declares empty if failed
      _tray->fill();
    }

  }
  else if( Constants::BeanDropCloseTimeUpS(Config::id()) - 5 == _coolTickUpS){
    _drumAgitator->setState( Motor::Forward, Constants::DRUM_AGITATOR_FAST_PWM(Config::id()) );
    _mainBlower->setSpeed(Constants::VFD_FREQ_BEAN_EXIT(Config::id()), false);
    // Remove the pulse to fast on cooler blower. It was added to
    // reduce smoke, but the unintended consequence was that it
    // over powered the main blower and left beans trapped in the
    // bean drop, that got crushed.
    // Leave it here and commented out in case we need to adjust
    // to some moderate speed above slow to handle smoke
    //_hwPwm[HwPwm::COOLER_BLOWER]->setState(HwPwm::FAST);
    //_hwPwm[HwPwm::COOLER_BLOWER_ALT]->setState(HwPwm::FAST);
  }
  else if( Constants::BeanDropCloseTimeUpS(Config::id())  == _coolTickUpS ){
 
    // RFW-295 must _always_ close even if it failed
    _beanDrop->execOK(BeanGate::CLOSE);
  }
  if( Constants::BeanDropCloseTimeUpS(Config::id()) + 5  == _coolTickUpS ){
    _mainBlower->setSpeed( Constants::VFD_FREQ_COOL(Config::id()), false);
    _coolerBlower->setState(Motor::Fast);
    _drumAgitator->setState( Motor::Off );

    _roastDrumBusy = false; // Signify that a new batch can be started
    g_sysMon->printf("roast drum not busy\r");
  }
  // RFW-577, keep blower on during cool
  else if( false && 30  == _coolTickUpS &&  Config::pyraHW() ){
     _mainBlower->setState( Motor::Off, true );
  }

  //
  // Exit the beans from the COOLER tray at the end of the cool
  //  This uses the down counter timerUntilDoneExitingDownS to time the actions
  //

  // If the beans have dropped to 100F, trick the roaster into initiating exiting process
  //  by setting the timerUntilDoneExitingDownS to the time of exiting and hence updating _timerUntilExitingDownS
  _tempSensor[TempSensor::TEMP_BEAN_COOLER]->getFValue(currentCoolTemp);
  if(currentCoolTemp <= Units::degFtoC(Constants::beanExitOpenIdealTempF(Config::id()))
    && not _beansCooled
    && not _beansStillInDrum 
    && not g_sysMon->isEventFailDetected( EventID::DrumEmpty,  EventSeverity::AllMask )
    && _coolTickUpS > 60                                                             // Probe has caught up
    && timerUntilDoneExitingDownS >  Constants::BeanExitOpenDurationS(Config::id()) +
                        Constants::coolingAgitatorSettleDurationDownS(Config::id())  // Beans still in tray                                       
  ){
    char printStr[] {"      "};
    Units::mColonS( printStr, _coolTickUpS);
    g_sysMon->printf("Bean Cooler reached 100F at %6s, m:s\r", printStr );
    _beansCooled = true;

    // Clear alarm since we're successfully cooling again
    if(g_sysMon->isEventFailDetected ( EventID::BeanCooling, EventSeverity::CriticalNotify))
    {
      g_sysMon->clearEvent(EventID::BeanCooling);
      g_sysMon->printf("CLEAR_FAILURE_ALARM: = BeanCooling\r");
    }

    // write successful cooling duration to NvStore
    if( NvError::Success != _nvStore->write( NvStore::Int_coolDurationS, static_cast<int32_t>(_coolTickUpS), true )){
      g_sysMon->printf("flash write failure\r");
    }

    // Fast forward to exiting
    if( Constants::enableTempBasedCoolTermination(Config::id()) ){

      // If we haven't turned off the cooling agitator yet, turn it off
      // Update timers to execute exiting
      timerUntilDoneExitingDownS = Constants::BeanExitOpenDurationS(Config::id()) + 
                      Constants::coolingAgitatorSettleDurationDownS(Config::id());
      _timerUntilExitingDownS = timerUntilDoneExitingDownS - 25;
    }
  }
  if(  not _beansCooled
    && not _beansStillInDrum
    && not g_sysMon->isEventFailDetected( EventID::DrumEmpty,  EventSeverity::AllMask )
    && timerUntilDoneExitingDownS  ==   Constants::BeanExitOpenDurationS(Config::id()) + 
                          Constants::coolingAgitatorSettleDurationDownS(Config::id())
    )
  {
    // Failed to cool to 100F before dropping beans
    if( NvError::Success != _nvStore->write( NvStore::Int_coolDurationS, static_cast<int32_t>(-1), true )){
      g_sysMon->printf("flash write failure\r");
    }
    g_sysMon->printf("Bean Cooler failed to reached 100F\r");
  }


  if (timerUntilDoneExitingDownS ==  Constants::BeanExitOpenDurationS(Config::id()) + 1 ){
    if( !Constants::coolerBlowerOnAtBeanExitOpen(Config::id()) ){
      _coolerBlower->setState(Motor::Idle);
      _heater->setHeaterState(Heater::HeaterState::Off);
    }
  }

  //
  // Finish 
  //

  if ( 0 == _timerUntilExitingDownS ) {

    this->MainEventManager.emitEvent(EventManager::Event::COOLING_COMPLETE);
  
  }

  if( _updateCoolTimers && not _beansStillInDrum)
  {
    advanceCoolCounters();
  }
}

void
Kiosk::coolEnd(){
  logTCretries();
  _timerUntilExitingDownS = -1;
}

//
// 
void
Kiosk::requestCoolBeansInDrum()
{
  // block the request if there are no beans to cool
  if( g_sysMon->isEventFailDetected( EventID::DrumEmpty,  EventSeverity::AllMask )){
    return;
  }

  // Call alarm, but only allowing coinciding alarms to dispatch, RFW-259
  g_sysMon->event( MsgType::AST, EventID::CoolBeansInDrum, true, 0);

  // Since _beansStillInDrum=true inhibits counters advancing, 
  // don't get stuck in this every cycle
  _beansStillInDrum = true;
  g_sysMon->printf( "Cooling beans in drum\r" );
  passiveCoolDrum();

}
void
Kiosk::passiveCoolDrum()
{
  // Turn the heaters off
  //
  _temperatureControlOff();

  _airController->setEnable(false);

  /* setting bypass to closed position, this corresponds to the drum being actively bypassed */
  _bypass->goToPosition( _bypass->closedPos() );

  /*  Blower On at the same full speed used to enter cool */
  _mainBlower->setSpeed(Constants::COOL_ENTRY_MAIN_BLOWER_PWM(Config::id()), false);

  /* Reverse Drum agitator direction */
  _drumAgitator->setDirection(Motor::State::Reverse);
  
  /* drum agitator slowest mode */
  _drumAgitator->setState( Motor::State::Slower );

  // Turn cooler blower to low
  _coolerBlower->setSpeed(200);
}

void
Kiosk::advanceCoolCounters()
{
  _timerUntilExitingDownS--; // note the post decrement sets _timerUntilExitingDownS negative at the end
  _coolTickUpS++;
}
