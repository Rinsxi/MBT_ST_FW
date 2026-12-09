
#include "ST_READY_StateMachine.h"
#include "StateMachineEvent.h"
#include "kiosk.h"
#include "systemMonitor.h"

#define SUBSTATE_HSM_LOG

#ifdef SUBSTATE_HSM_LOG

namespace{
  // these must match the order defined in the header file
  char const * const _StateNameStr[]{
    "ENTRY",
    "COOL_TRAY",
    "HOT_TRAY",
    "EXIT"
  };

}

#define HSM_LOG(...) \
do {  \
  g_sysMon->printf("READY:%s : ",_StateNameStr[static_cast<uint8_t>(currentState)]);\
  g_sysMon->printf(__VA_ARGS__);                                                     \
  g_sysMon->printf("\r");                                                            \
} while(false)

#else
#define HSM_LOG(...) //empty line 
#endif



ST_READY_internalEventManager::Event ST_READY_internalEventManager::getEvent(){
  return static_cast<Event>(_queuePtr->getValue());
}
bool ST_READY_internalEventManager::emitEvent(ST_READY_internalEventManager::Event eventToEmit){ 
  return _queuePtr->addValue(static_cast<uint8_t>(eventToEmit));
}

void ST_READY_StateMachine::run(EventManager::Event event, uint32_t curTime){
  // in the event that external process triggers STATE_FINISHED, go directly to Exit
  if (event == EventManager::Event::STATE_FINISHED) { currentState = State::EXIT; };

  ST_READY_internalEventManager::Event internal_event = ST_READY_internalEventManager::Event::NO_EVENT; 
  //external events take priority over internal events
  if(event == EventManager::Event::NO_EVENT){
    internal_event = _internalEventManager.getEvent();
    if (internal_event != ST_READY_internalEventManager::Event::NO_EVENT){
      HSM_LOG(" internal_event: %d", static_cast<uint8_t>(internal_event));
    }
  }
  
  static bool transition = true; //just for logging
  //run timers
  _timer1.run(curTime);


  for (uint32_t i = 0; i < NUM_TIMERS; i++){
    _internalTimerList[i].run(curTime);
  }
   
  nextState = currentState;

  switch(currentState){
    case State::ENTRY:
      if ( _kiosk->_bluCoolingTrayStepperGate != nullptr ){
        _kiosk->_bluCoolingTrayStepperGate->selfTest();
      }
      HSM_LOG("");
      _kiosk->_beanLoad->execOK(BeanGate::CLOSE);
      if( _kiosk->_preserveBeanSlide ){
        _kiosk->_preserveBeanSlide = false;
      }
      else{
        _kiosk->_beanDrop->execOK(BeanGate::CLOSE);
      }

      if (_kiosk->_heaterBypassStepperGate != nullptr){
        _kiosk->_heaterBypassStepperGate->execOK(StepperGate::OPEN);
      }
      // stop bean loader purge on entry to ready
      _kiosk->_bluLoader->sendCommand(BluLoader::Commands::STOP);
      _kiosk->_stateTick = 0;

      _kiosk->_drumAgitator->setDirection(Motor::State::Forward);
      _kiosk->StReadyEntryState();
      _kiosk->verifyMotorDriverChips();

      _kiosk->_tempSensor[TempSensor::TEMP_BEAN_COOLER]->getFValue(_beanCoolerTempC);


      _internalTimerList[0].init(7000 * millisecond, ST_READY_internalEventManager::Event::SLEEP_BYPASS, curTime); 

      // _kiosk->_heaterBypassMotorDriver->chip_sleep();
      if (_beanCoolerTempC > 100){
        nextState = State::HOT_TRAY;
      }
      else {
        nextState = State::COOL_TRAY;
      }
      break;

    case State::HOT_TRAY:
      if(transition){
        HSM_LOG("");
        _kiosk->_coolerBlower->setState(Motor::Fast);
        transition = false;
      }

      switch(internal_event){
        case ST_READY_internalEventManager::Event::TRAY_COOLED:
          // HSM_LOG("tick");
          // _kiosk->StReadyMainTick();
          nextState = State::COOL_TRAY; 
          break;
        default:
          if (_beanCoolerTempC < 100){
            _internalEventManager.emitEvent(ST_READY_internalEventManager::Event::TRAY_COOLED);
          }
          break;
      }
      break;

    case State::COOL_TRAY:
      if(transition){
        HSM_LOG("");
        _kiosk->_coolerBlower->setState(Motor::Idle, false);
        //deactivate booster fan
        _kiosk->_coolingBoosterFan->reset();
        transition = false;
      }
      switch(internal_event){
        case ST_READY_internalEventManager::Event::TRAY_HOT:
          nextState = State::HOT_TRAY; 
          break;

        default:{
          if( _beanCoolerTempC > 100 ){
            _internalEventManager.emitEvent(ST_READY_internalEventManager::Event::TRAY_HOT);
          }
          break;
        }
      }
      break;

    case State::EXIT:
      HSM_LOG("");
      //clean up
      
      // _kiosk->_heaterBypassMotorDriver->chip_wake();
      _internalEventManager.clearAllEvents();
      //disable all timers
      _timer1.disable();
      for (uint32_t i = 0; i < NUM_TIMERS; i++){
        _internalTimerList[i].disable();
      }

      nextState = State::ENTRY;
      break;
    
    default:
      break;
  }
  
  //respond to external events regardless of internal state
  switch(event){
    case EventManager::Event::STATE_TICK:
      _kiosk->StReadyMainTick();
      _kiosk->_tempSensor[TempSensor::TEMP_BEAN_COOLER]->getFValue(_beanCoolerTempC);
      break;
    default:
      break;
  }

  switch(internal_event){
    case ST_READY_internalEventManager::Event::SLEEP_BYPASS:
      // _kiosk->_heaterBypassStepperGate->setHoldingMode(false);
      _kiosk->_heaterBypassMotorDriver->disableDriver();
      break;
    default:
      break;
  }
  if (currentState != nextState){
    // just for logging
    transition = true;
  }

  currentState = nextState;

}
