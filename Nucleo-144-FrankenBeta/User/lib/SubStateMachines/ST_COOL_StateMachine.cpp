#include "ST_COOL_StateMachine.h"
#include "StateMachineEvent.h"
#include "ST_PURGE_StateMachine.h"
#include "kiosk.h"
#include "systemMonitor.h"

#define SUBSTATE_HSM_LOG

#ifdef SUBSTATE_HSM_LOG

// enum class State {
//     ENTRY,
//     DROP_BEANS, 
//     BEAN_TEMP_RISING,
//     COOL_BEANS,
//     EXIT
// };
namespace{
  char const * const _moduleString = "COOL";
  // these must match the order defined in the header file
  char const * const _StateNameStr[]{
    "ENTRY",
    "DROP_BEANS",
    "BEAN_TEMP_RISING",
    "COOL_BEANS",
    "COOL_BEANS_IN_DRUM",
    "EXIT"
  };


 
}

#define HSM_LOG(...) \
do {  \
  g_sysMon->printf("%s:%s : ", _moduleString, _StateNameStr[static_cast<uint8_t>(currentState)]);\
  g_sysMon->printf(__VA_ARGS__);                                                     \
  g_sysMon->printf("\r");                                                            \
} while(false)

#else
#define HSM_LOG(...) //empty line 
#endif



ST_COOL_internalEventManager::Event ST_COOL_internalEventManager::getEvent(){
return static_cast<Event>(_queuePtr->getValue());
}

bool ST_COOL_internalEventManager::emitEvent(ST_COOL_internalEventManager::Event eventToEmit){ 
  return _queuePtr->addValue(static_cast<uint8_t>(eventToEmit));
}

void ST_COOL_StateMachine::run(EventManager::Event event, uint32_t curTime){
  // in the event that external process triggers STATE_FINISHED, go directly to Exit
  if (event == EventManager::Event::STATE_FINISHED) { currentState = State::EXIT; };

  ST_COOL_internalEventManager::Event internal_event = ST_COOL_internalEventManager::Event::NO_EVENT; 
  //external events take priority over internal events
  if(event == EventManager::Event::NO_EVENT){
    internal_event = _internalEventManager.getEvent();
    if( internal_event != ST_COOL_internalEventManager::Event::NO_EVENT
        && internal_event != ST_COOL_internalEventManager::Event::POLL_BEAN_COOLER_TEMP
        && internal_event != ST_COOL_internalEventManager::Event::DITHER_SPEED_COMMAND
        && internal_event != ST_COOL_internalEventManager::Event::TICK )
    {
      HSM_LOG(" internal_event: %d", static_cast<uint8_t>(internal_event));
    }
  }
  
  //run timers
  _timer1.run(curTime);
  _internalTimer1.run(curTime);
  _internalTimer2.run(curTime);
  _internalTimer3.run(curTime);
   
  nextState = currentState;

  switch(currentState){
    case State::ENTRY:
      if(stateEntry){
        HSM_LOG("");
        //activate booster fan
        _kiosk->_coolingBoosterFan->set();
        // _kiosk->_tempSensor[TempSensor::TEMP_BEAN_COOLER]->getFValue(this->_coolingTargetTempC);
        this->_coolingTargetTempC = this->getFixedTempTargetC();
        // HSM_LOG("temp sensor raw value: %3.2f", _coolingTargetTempC);
        // HSM_LOG("Ambient offset value: %3.2f", this->getAmbientOffsetTargetC());
        // _coolingTargetTempC += this->getAmbientOffsetTargetC();
        g_sysMon->printf("Bean Cooling target: %3.2f F \r",Units::fDegCtoF(_coolingTargetTempC));
        _kiosk->_mainBlower->setSpeed(Constants::COOL_ENTRY_MAIN_BLOWER_PWM(Config::id()), true);
        _kiosk->_coolerBlower->setState(Motor::Fast);
        _kiosk->_bypass->goToPosition( _kiosk->_bypass->closedPos() );
        _trayLevelShakePending = false;
        _trayLevelShakeDone = false;
        _internalTimer2.init(1000 * millisecond, ST_COOL_internalEventManager::Event::POLL_BEAN_COOLER_TEMP, curTime, false);
        _internalTimer3.init(5000 * millisecond, ST_COOL_internalEventManager::Event::DITHER_SPEED_COMMAND, curTime, false);
      }
      this->entrySubState();
      _kiosk->_stateTick = 0;
      nextState = State::DROP_BEANS;
      break;

    case State::DROP_BEANS:
      if(stateEntry){
        _kiosk->_beanDrop->execOK(BeanGate::OPEN);
        if( !(_kiosk->_testMode & Kiosk::RoasterHotTest )){
          _kiosk->_tray->fill();
        }
        //use process from purge state to ensure beans not left in drum
        _kiosk->_ST_Purge->dropBeans();
        _kiosk->_ST_Purge->run(EventManager::Event::NO_EVENT, curTime);
        //timeout just in case there is an internal problem in purge;
        _internalTimer1.init(60000  * millisecond, ST_COOL_internalEventManager::Event::BEAN_DROP_OPEN_TIMEOUT, curTime);
        HSM_LOG("");
      }
      _kiosk->_ST_Purge->run(EventManager::Event::NO_EVENT, curTime);
      switch (event){
        case EventManager::Event::BEANS_PURGED_FROM_DRUM:
          _internalTimer1.disable();
          _kiosk->_ST_Purge->run(EventManager::Event::STATE_FINISHED, curTime);
          _kiosk->_beanDrop->execOK(BeanGate::CLOSE);
          if (!_trayLevelShakeDone) {
            _trayLevelShakePending = true;
          }
          _kiosk->_drumAgitator->setState( Motor::Off );
          nextState = State::BEAN_TEMP_RISING;
          break;
        default:
          break;
      }
      switch(internal_event){
        case ST_COOL_internalEventManager::Event::BEAN_DROP_OPEN_TIMEOUT:
          _kiosk->_beanDrop->execOK(BeanGate::CLOSE);
          if (!_trayLevelShakeDone) {
            _trayLevelShakePending = true;
          }
          _internalTimer1.init(15000  * millisecond, ST_COOL_internalEventManager::Event::BEAN_DROP_CLOSE_TIMEOUT, curTime);
          break;
        case ST_COOL_internalEventManager::Event::BEAN_DROP_CLOSE_TIMEOUT:
          // _kiosk->_coolerBlower->setState(Motor::Fast);
          _kiosk->_drumAgitator->setState( Motor::Off );
          nextState = State::BEAN_TEMP_RISING;
          break;
        default:
          break;
      }
      break;

    case State::BEAN_TEMP_RISING:
      if(stateEntry){
        HSM_LOG("");
        _coolStartTime = curTime;
        /* wait for 30s before timing out */
        _internalTimer1.init(30 * 1000 * millisecond, ST_COOL_internalEventManager::Event::STATE_TIMEOUT, curTime);
        _internalEventManager.emitEvent(ST_COOL_internalEventManager::Event::TRAY_TEMP_ABOVE_TARGET);
      }
      switch (internal_event) {
        case ST_COOL_internalEventManager::Event::STATE_TIMEOUT:
        {
          g_nvStore->write( NvStore::Int_coolDurationS, -1, true );
          HSM_LOG("timed out waiting for bean temp to rise above target: curTemp: %d, target: %d", Units::degCtoF(_currentCoolerTemp), Units::degCtoF(_coolingTargetTempC));
          
          if( Kiosk::RoasterHotTest & _kiosk->_testMode )
          {
            /*
              Hot test runs with no beans, so the cooler temp never rises and
              there is nothing to cool in the drum. End the cool cycle here,
              the way it ended before the cool in drum state existed.
            */
            HSM_LOG("hot test: ending cool without cooling in drum");
            _kiosk->MainEventManager.emitEvent(EventManager::Event::COOLING_COMPLETE);
            break;
          }

          g_sysMon->event( MsgType::AST, EventID::BeanCoolingRiseTimeout, true, 0 );

          if( g_sysMon->isEventFailDetected( EventID::DrumEmpty, EventSeverity::AllMask ) )
          {
            /*  if a drum empty fail is detected proceed to cool beans state  */
            nextState = State::COOL_BEANS;
          }
          else
          {
            /*
              If DrumEmpty is not detected but the cooler temperature never rises, we may have failed to drop beans into the cooling tray.
              Default to cooling in the drum and require the user to eject the beans manually.
           */
            nextState = State::COOL_BEANS_IN_DRUM;
          }
          break;
        }
        case ST_COOL_internalEventManager::Event::TRAY_TEMP_ABOVE_TARGET:
        {
          nextState = State::COOL_BEANS;
          break; 
        }

        default:
        
          break;
      }
      break;

    case State::COOL_BEANS:
      if(stateEntry){
        HSM_LOG("");
        /* Hold until coolStateDurationS from cool entry. Bean drop is inside that window. */
        int elapsedS = _kiosk->_stateTick;
        int coolS = Constants::coolStateDurationS(Config::id());
        int remainS = (elapsedS >= coolS) ? 1 : (coolS - elapsedS);
        _internalTimer1.init(static_cast<uint32_t>(remainS) * 1000 * millisecond, ST_COOL_internalEventManager::Event::BEANS_COOLED, curTime);
      }
      switch (internal_event) {
        case ST_COOL_internalEventManager::Event::STATE_TIMEOUT:
          // bad filter beans error
          HSM_LOG("timed out waiting for bean temp to reach target: curTemp: %d, target: %d", Units::degCtoF(_currentCoolerTemp), Units::degCtoF(_coolingTargetTempC));
          g_sysMon->event( MsgType::AST, EventID::BeanCoolingTimeout, true, 0 );
          g_nvStore->write( NvStore::Int_coolDurationS, -1, true );
          _kiosk->MainEventManager.emitEvent(EventManager::Event::COOLING_COMPLETE);
          break;
        case ST_COOL_internalEventManager::Event::BEANS_COOLED:
        {
          // uint32_t coolingDuration = _coolStartTime - curTime;
          char printStr[] {"      "};
          Units::mColonS( printStr, _kiosk->_stateTick);
          g_sysMon->printf("Cooling interval complete at %6s, m:s\r", printStr );
          g_nvStore->write( NvStore::Int_coolDurationS, _kiosk->_stateTick, true );
          g_sysMon->event( MsgType::AST, EventID::BeanCoolingRiseTimeout, false, 0 );

          if(_kiosk->_stateTick > Constants::BeanCoolingTimeoutWarningTwoSeconds(Config::id())){
            g_sysMon->event( MsgType::AST, EventID::BeanCoolingWarning2, SysMonResult::Fail , 0 );
          }
          else if (_kiosk->_stateTick > Constants::BeanCoolingTimeoutWarningOneSeconds(Config::id())){
            g_sysMon->event( MsgType::AST, EventID::BeanCoolingWarning1, SysMonResult::Fail , 0 );
          }
          else {
            g_sysMon->event( MsgType::AST, EventID::BeanCoolingWarning1, SysMonResult::Pass , 0 );
            g_sysMon->event( MsgType::AST, EventID::BeanCoolingWarning1, SysMonResult::Pass , 0 );
          }

          _kiosk->MainEventManager.emitEvent(EventManager::Event::COOLING_COMPLETE);
        }
          break; 

        default:
          break;
      }
      break;
    case State::COOL_BEANS_IN_DRUM:
    {
      if(stateEntry)
      {
        HSM_LOG("");
        /* add periodic timer to call tick event */
        _internalTimer3.init(1000  * millisecond, ST_COOL_internalEventManager::Event::TICK, curTime, false); //repeating timer

        /* reset cool in drum flag */
        _coolInDrumComplete = false;
      }

      /* Spin until bean probe reaches target temp. Continue even if
         thermocouple is broken or _beanProbeTemp is invalid — halting
         early risks leaving hot beans in the drum. */
     
      switch(internal_event)
      {
        case ST_COOL_internalEventManager::Event::TICK:
        {
          /* periodically check if we have completed cooling */
          if (  _beanProbeTemp < _safeCoolInDrumBeanTempC /* wait for bean probe temperature to reach target */
                && !_coolInDrumComplete /* only emit event once when cooling is complete */ )
          {
            _internalEventManager.emitEvent(ST_COOL_internalEventManager::Event::BEANS_COOLED);
            _coolInDrumComplete = true;
          }
          
          break;
        }
        case ST_COOL_internalEventManager::Event::BEANS_COOLED:
        {
          /*  Let app side know that cooling in drum is completed, this will require servicing the roaster */
          if( !(Kiosk::RoasterHotTest & _kiosk->_testMode) )
          {
            g_sysMon->event( MsgType::AST, EventID::CoolingInDrumCompleted, SysMonResult::Fail , 0 );
          }

          /* go to ready state  */
          _kiosk->MainEventManager.emitEvent(EventManager::Event::COOLING_COMPLETE);
          break;
        }
        default:
        {
          /* do nothing in default state */
          break;
        }
      }
      break;
    }
    case State::EXIT:
      HSM_LOG("");
      /* setIdleConditions() already ran and parked the blower near off.
         Leave preheat's speed alone when cool finishes into a running preheat. */
      if( _kiosk->_nextState != Kiosk::ST_PREHEAT ){
        _kiosk->_mainBlower->setSpeed(Constants::COOL_EXIT_MAIN_BLOWER_PWM(Config::id()), true);
      }
      _coolingTargetTempC = 0; // for logging
      _trayLevelShakePending = false;
      //clean up
      _internalEventManager.clearAllEvents();
      //disable all timers
      _timer1.disable();
      _internalTimer1.disable();
      _internalTimer2.disable();
      _internalTimer3.disable();

      nextState = State::ENTRY;
      break;
    
    default:
      break;
  }

  // events not conditioned on substate
  switch(internal_event){
    case ST_COOL_internalEventManager::Event::POLL_BEAN_COOLER_TEMP:
      _kiosk->_tempSensor[TempSensor::TEMP_BEAN_COOLER]->getFValue(_currentCoolerTemp);
      _kiosk->_tempSensor[TempSensor::TEMP_FRONT_BEAN_PROBE]->getFValue( (_beanProbeTemp) );
      break; 
    case ST_COOL_internalEventManager::Event::DITHER_SPEED_COMMAND:
      {
        static bool toggle = true;
        int curSpeed = _kiosk->_coolerBlower->getSetSpeed();
        int dither_value = toggle ? 25 : -25;
        toggle = !toggle;
        _kiosk->_coolerBlower->setSpeed(curSpeed + dither_value);
      }
    default:
      break;
  }

  // Beans are in the tray once the drum slide finishes closing. Shake then.
  if (_trayLevelShakePending && !_trayLevelShakeDone) {
    StepperGate * drumSlide = _kiosk->_beanSlideStepperGate;
    if (!drumSlide) {
      _trayLevelShakePending = false;
      _trayLevelShakeDone = true;
    } else if (!drumSlide->opening() && drumSlide->doneMoving()) {
      BluCoolingTray * tray = _kiosk->_bluCoolingTrayStepperGate;
      if (!tray || tray->levelBeans()) {
        _trayLevelShakePending = false;
        _trayLevelShakeDone = true;
      }
    }
  }

  if (currentState != nextState){
    stateEntry = true;
  }else{
    stateEntry = false;
  }

  currentState = nextState;

}

void ST_COOL_StateMachine::entrySubState(){
    _kiosk->coolStart();
    _kiosk->_temperatureControlOff();
    _kiosk->_roastLimiter->setTarget(_kiosk->_preheatTarget - Units::deltaFtoC(20));
}

float ST_COOL_StateMachine::getAmbientOffsetTargetC(){ 
  int32_t coolerBlowerAmbientTempOffsetF = 0;
  g_nvStore->read( NvStore::Int_CoolerBlowerAmbientTempOffsetF, coolerBlowerAmbientTempOffsetF);
  return
      coolerBlowerAmbientTempOffsetF == 0
      ? Constants::CoolerTemperatureTargetAmbientOffsetC(Config::id()) 
      : Units::deltaFtoC(coolerBlowerAmbientTempOffsetF);
      ;
}

float ST_COOL_StateMachine::getFixedTempTargetC(){  
  int32_t coolerBlowerFixedTempTargetF = 0;
  g_nvStore->read( NvStore::Int_CoolerBlowerFixedTempTargetF, coolerBlowerFixedTempTargetF);
  return
      coolerBlowerFixedTempTargetF == 0
      ? Constants::CoolerTemperatureFixedTargetC(Config::id()) 
      : Units::degFtoC(coolerBlowerFixedTempTargetF);
      ;
}
// void ST_COOL_StateMachine::mainSubState(){
//
// }
