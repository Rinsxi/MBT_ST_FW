#include "ST_PURGE_StateMachine.h"
#include "StateMachineEvent.h"
#include "drumAgitatorStepper.h"
#include "kiosk.h"
#include "systemMonitor.h"

#define SUBSTATE_HSM_LOG

#ifdef SUBSTATE_HSM_LOG

namespace{
  // these must match the order defined in the header file
  char const * const _StateNameStr[]{
        "ENTRY",
        "BEANS_DROPPING",
        "EXIT"
  };

}

#define HSM_LOG(...) \
do {  \
  g_sysMon->printf("Purge curState:%s nextState %s : ",_StateNameStr[static_cast<uint8_t>(currentState)],_StateNameStr[static_cast<uint8_t>(nextState)]);\
  g_sysMon->printf(__VA_ARGS__);                                                     \
  g_sysMon->printf("\r");                                                            \
} while(false)

#else
#define HSM_LOG(...) //empty line 
#endif

ST_PURGE_internalEventManager::Event ST_PURGE_internalEventManager::getEvent(){
  return static_cast<Event>(_queuePtr->getValue());
}

bool ST_PURGE_internalEventManager::emitEvent(ST_PURGE_internalEventManager::Event eventToEmit){ 
  return _queuePtr->addValue(static_cast<uint8_t>(eventToEmit));
}

void ST_PURGE_StateMachine::run(EventManager::Event event, uint32_t curTime){
  // in the event that external process triggers STATE_FINISHED, go directly to Exit
  if (event == EventManager::Event::STATE_FINISHED) { currentState = State::EXIT; };

  ST_PURGE_internalEventManager::Event internal_event = ST_PURGE_internalEventManager::Event::NO_EVENT; 
  //external events take priority over internal events
  if(event == EventManager::Event::NO_EVENT){
    internal_event = _internalEventManager.getEvent();
    if (internal_event != ST_PURGE_internalEventManager::Event::NO_EVENT && internal_event != ST_PURGE_internalEventManager::Event::TICK){
      HSM_LOG(" internal_event: %d", static_cast<uint8_t>(internal_event));
    }
  }
  
  //run timers
  _timer1.run(curTime);

  for (uint32_t i = 0; i < NUM_TIMERS; i++){
    _internalTimerList[i].run(curTime);
  }

   
  nextState = currentState;

  switch(currentState){
    case State::ENTRY:
      if(_stateEntry){
        _preserveMainBlowerSpeed = false;
        if ( _kiosk->_bluCoolingTrayStepperGate != nullptr ){
          _kiosk->_bluCoolingTrayStepperGate->goToHomePosition();
        }
        _internalTimerList[0].init(15000 * millisecond, ST_PURGE_internalEventManager::Event::COOLING_TRAY_TIMEOUT, curTime); 
        HSM_LOG("");
      }
      switch(internal_event){
        case ST_PURGE_internalEventManager::Event::TRAY_READY:
          _kiosk->_beanDrop->execOK(BeanGate::OPEN);
          _kiosk->_tray->fill();
          nextState = State::BEANS_DROPPING;
          break;
        case ST_PURGE_internalEventManager::Event::COOLING_TRAY_TIMEOUT:
          // failed
          _kiosk->Shutdown_Event();
          break;
        default:
          if(_kiosk->_bluCoolingTrayStepperGate != nullptr &&
             _kiosk->_bluCoolingTrayStepperGate->getTrayStatus() == BluCoolingTray::BluTrayStatus::Ready){
            _internalEventManager.emitEvent(ST_PURGE_internalEventManager::Event::TRAY_READY);
          }
          break;
      }
      break;
    
    case State::BEANS_DROPPING:
      if( _stateEntry ){
        _internalTimerList[0].init(7000 * millisecond, ST_PURGE_internalEventManager::Event::TRIGGER_DRUM_AG, curTime); 
      }
      switch(internal_event){
        case ST_PURGE_internalEventManager::Event::TRIGGER_DRUM_AG:
          // _kiosk->_drumAgitator->setDirection(Motor::State::Forward);
          _kiosk->_drumAgitator->setState( Motor::Fast );
          if( !_preserveMainBlowerSpeed ){
            _kiosk->_mainBlower->setSpeed(800, false);
          }
          _internalTimerList[0].init(10000 * millisecond, ST_PURGE_internalEventManager::Event::BEAN_CLEAR_TIMEOUT, curTime); 
          _internalTimerList[1].init(1000 * millisecond, ST_PURGE_internalEventManager::Event::STOP_DRUM_AG, curTime); 
          _internalTimerList[2].init(7000 * millisecond, ST_PURGE_internalEventManager::Event::SLOW_BLOWER, curTime); 
          break;
        case ST_PURGE_internalEventManager::Event::STOP_DRUM_AG:
          // _kiosk->_drumAgitator->setDirection(Motor::State::Reverse);
          _kiosk->_drumAgitator->setState( Motor::Off );
          _internalTimerList[1].init(1000 * millisecond, ST_PURGE_internalEventManager::Event::REVERSE_DRUM_AG, curTime); 
          break;
        case ST_PURGE_internalEventManager::Event::REVERSE_DRUM_AG:
          // _kiosk->_drumAgitator->setDirection(Motor::State::Forward);
          _kiosk->_drumAgitator->reverseDirection();
          _kiosk->_drumAgitator->setState( Motor::Fast );
          _internalTimerList[1].init(2000 * millisecond, ST_PURGE_internalEventManager::Event::STOP_DRUM_AG, curTime); 
          break;
        case ST_PURGE_internalEventManager::Event::SLOW_BLOWER:
          if( !_preserveMainBlowerSpeed ){
            _kiosk->_mainBlower->setSpeed(300, false);
          }
          break;
        case ST_PURGE_internalEventManager::Event::BEAN_CLEAR_TIMEOUT:
          //if beans are hot, enter cooling,
          //else go to ready through Shutdown_Event
          // _kiosk->Shutdown_Event();
          _externalEventManager.emitEvent(EventManager::Event::BEANS_PURGED_FROM_DRUM);
          
          break;
        default:
          break;
      }
      break;


    case State::EXIT:
      // HSM_LOG("");
      _preserveMainBlowerSpeed = false;
      _kiosk->_beanDrop->execOK(BeanGate::CLOSE);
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
  
  if (currentState != nextState){
    // just for logging
    HSM_LOG("");
    _stateEntry = true;
  }
  else{
    _stateEntry = false;
  }

  currentState = nextState;

}

void ST_PURGE_StateMachine::dropBeans(){
  currentState = State::BEANS_DROPPING;
  _stateEntry = true;
  _preserveMainBlowerSpeed = true;
}

