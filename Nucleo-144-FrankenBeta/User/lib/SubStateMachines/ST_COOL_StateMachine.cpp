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
        _minimumCoolingDwellRequired = false;
        //activate booster fan
        _kiosk->_coolingBoosterFan->set();
        // _kiosk->_tempSensor[TempSensor::TEMP_BEAN_COOLER]->getFValue(this->_coolingTargetTempC);
        this->_coolingTargetTempC = this->getFixedTempTargetC();
        // HSM_LOG("temp sensor raw value: %3.2f", _coolingTargetTempC);
        // HSM_LOG("Ambient offset value: %3.2f", this->getAmbientOffsetTargetC());
        // _coolingTargetTempC += this->getAmbientOffsetTargetC();
        g_sysMon->printf("Bean Cooling target: %3.2f F \r",Units::fDegCtoF(_coolingTargetTempC));
        _kiosk->_mainBlower->setSpeed(Constants::CO_START_VFD_PWM(Config::id()), true);
        _kiosk->_coolerBlower->setState(Motor::Fast);
        _kiosk->_bypass->goToPosition( _kiosk->_bypass->closedPos() );
        _internalTimer2.init(1000 * millisecond, ST_COOL_internalEventManager::Event::POLL_BEAN_COOLER_TEMP, curTime, false);
        _internalTimer3.init(5000 * millisecond, ST_COOL_internalEventManager::Event::DITHER_SPEED_COMMAND, curTime, false);
      }
      this->entrySubState();
      _kiosk->_stateTick = 0;
      nextState = State::DROP_BEANS;
      break;

    case State::DROP_BEANS:
      if(stateEntry){
        /*
          Capture the cooler baseline immediately before opening the bean gate.
          Track the peak from this point through the rise-detection window so a
          short temperature increase during the purge is not missed.
        */
        _kiosk->_tempSensor[TempSensor::TEMP_BEAN_COOLER]->getFValue(_currentCoolerTemp);
        _coolerTempBeforeBeanDropC = _currentCoolerTemp;
        _peakCoolerTempAfterBeanDropC = _currentCoolerTemp;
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
          _kiosk->_drumAgitator->setState( Motor::Off );
          _kiosk->_mainBlower->setSpeed( Constants::VFD_FREQ_COOL(Config::id()), false);
          nextState = State::BEAN_TEMP_RISING;
          break;
        default:
          break;
      }
      switch(internal_event){
        case ST_COOL_internalEventManager::Event::BEAN_DROP_OPEN_TIMEOUT:
          _kiosk->_beanDrop->execOK(BeanGate::CLOSE);
          _internalTimer1.init(15000  * millisecond, ST_COOL_internalEventManager::Event::BEAN_DROP_CLOSE_TIMEOUT, curTime);
          break;
        case ST_COOL_internalEventManager::Event::BEAN_DROP_CLOSE_TIMEOUT:
          _kiosk->_mainBlower->setSpeed( Constants::VFD_FREQ_COOL(Config::id()), false);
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
      }
      switch (internal_event) {
        case ST_COOL_internalEventManager::Event::STATE_TIMEOUT:
        {
          g_nvStore->write( NvStore::Int_coolDurationS, -1, true );
          HSM_LOG("bean drop detection timeout: baseline: %dF, peak: %dF, rise: %dF, absolute target: %dF, rise target: %dF",
                  Units::degCtoF(_coolerTempBeforeBeanDropC),
                  Units::degCtoF(_peakCoolerTempAfterBeanDropC),
                  Units::deltaCtoF(_peakCoolerTempAfterBeanDropC - _coolerTempBeforeBeanDropC),
                  Units::degCtoF(_coolingTargetTempC),
                  Units::deltaCtoF(_beanDropMinCoolerRiseC));
          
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

          if( g_sysMon->isEventFailDetected( EventID::DrumEmpty, EventSeverity::AllMask ) )
          {
            /*  if a drum empty fail is detected proceed to cool beans state  */
            nextState = State::COOL_BEANS;
          }
          else if( beanDropDetected() )
          {
            /*
              A cooler rise proves the beans reached the tray, but a batch
              that never reached the cooling target is already below the
              normal COOL_BEANS completion threshold. Require the existing
              minimum cooling dwell unless the tray later reaches the target.
            */
            _minimumCoolingDwellRequired =
                _peakCoolerTempAfterBeanDropC < _coolingTargetTempC;
            nextState = State::COOL_BEANS;
          }
          else
          {
            /*
              If DrumEmpty is not detected, the cooler peak remains below the
              configured cooling target, and the cooler rise remains below
              the configured minimum, we may have failed to drop beans into
              the cooling tray.
              Default to cooling in the drum and require the user to eject the beans manually.
           */
            g_sysMon->event( MsgType::AST, EventID::BeanCoolingRiseTimeout, true, 0 );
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
          /*
            Preserve the original transition: normal batches must first heat
            the cooler to the configured target before COOL_BEANS can finish
            when the temperature falls back below it. The rise criterion is
            only a fallback when this state times out.
          */
          if (_currentCoolerTemp > _coolingTargetTempC){
            _internalEventManager.emitEvent(ST_COOL_internalEventManager::Event::TRAY_TEMP_ABOVE_TARGET);
          }
          break;
      }
      break;

    case State::COOL_BEANS:
      if(stateEntry){
        HSM_LOG("");
        _internalTimer1.init(Constants::BeanCoolingTimeoutCriticalSeconds(Config::id()) * 1000 * millisecond, ST_COOL_internalEventManager::Event::STATE_TIMEOUT, curTime);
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
          g_sysMon->printf("Bean Cooler reached %3.2F at %6s, m:s\r",Units::fDegCtoF(_coolingTargetTempC), printStr );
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
        {
          if (_minimumCoolingDwellRequired
              && _currentCoolerTemp >= _coolingTargetTempC)
          {
            /* The tray reached the target after the rise-only timeout. */
            _minimumCoolingDwellRequired = false;
          }

          uint32_t const minimumCoolingDwellUs =
              static_cast<uint32_t>(Constants::minCoolingTime(Config::id()))
              * 1000U * millisecond;
          bool const minimumCoolingDwellComplete =
              (curTime - _coolStartTime) >= minimumCoolingDwellUs;

          if (_currentCoolerTemp < _coolingTargetTempC
              && (not _minimumCoolingDwellRequired || minimumCoolingDwellComplete))
          {
            _internalEventManager.emitEvent(ST_COOL_internalEventManager::Event::BEANS_COOLED);
          }
          break;
        }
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
      _coolingTargetTempC = 0; // for logging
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
      if( (currentState == State::DROP_BEANS || currentState == State::BEAN_TEMP_RISING)
          && _currentCoolerTemp > _peakCoolerTempAfterBeanDropC )
      {
        _peakCoolerTempAfterBeanDropC = _currentCoolerTemp;
      }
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

bool ST_COOL_StateMachine::beanDropDetected() const
{
  return _peakCoolerTempAfterBeanDropC >= _coolingTargetTempC
      || (_peakCoolerTempAfterBeanDropC - _coolerTempBeforeBeanDropC) >= _beanDropMinCoolerRiseC;
}
// void ST_COOL_StateMachine::mainSubState(){
//
// }
