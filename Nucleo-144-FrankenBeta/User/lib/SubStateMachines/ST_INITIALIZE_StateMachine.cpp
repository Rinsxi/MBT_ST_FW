#include "ST_INITIALIZE_StateMachine.h"
#include "Motor-MCT8329a.h"
#include "StateMachineEvent.h"
#include "kiosk.h"
#include "msgTables.h"
#include "systemMonitor.h"

#define SUBSTATE_HSM_LOG

#ifdef SUBSTATE_HSM_LOG

namespace{
  // these must match the order defined in the header file
  char const * const _StateNameStr[]{
    "ENTRY",
    "WAITING_FOR_STABLE_BLOWERS",
    "MAIN",
    "EXIT"
  };
  char const * const _EventNameStr[]{
    "",
    "",
    "COOLER_BLOWER_STABLE",
    "CHECK_MOTOR_STATUS"
  };
}

#define HSM_LOG(...) \
do {  \
  g_sysMon->printf("INITIALIZE:%s : ",_StateNameStr[static_cast<uint8_t>(currentState)]);\
  g_sysMon->printf(__VA_ARGS__);                                                     \
  g_sysMon->printf("\r");                                                            \
} while(false)

#else
#define HSM_LOG(...) //empty line 
#endif



ST_INITIALIZE_internalEventManager::Event ST_INITIALIZE_internalEventManager::getEvent(){
return static_cast<Event>(_queuePtr->getValue());
}

bool ST_INITIALIZE_internalEventManager::emitEvent(ST_INITIALIZE_internalEventManager::Event eventToEmit){ 
  return _queuePtr->addValue(static_cast<uint8_t>(eventToEmit));
}
void ST_INITIALIZE_StateMachine::run(EventManager::Event event, uint32_t curTime){
  // in the event that external process triggers STATE_FINISHED, go directly to Exit
  if (event == EventManager::Event::STATE_FINISHED) { currentState = State::EXIT; };

  ST_INITIALIZE_internalEventManager::Event internal_event = ST_INITIALIZE_internalEventManager::Event::NO_EVENT; 
  //external events take priority over internal events
  if(event == EventManager::Event::NO_EVENT){
    internal_event = _internalEventManager.getEvent();
    if (internal_event != ST_INITIALIZE_internalEventManager::Event::NO_EVENT && internal_event != ST_INITIALIZE_internalEventManager::Event::CHECK_MOTOR_STATUS){
      HSM_LOG(" internal_event: %s", _EventNameStr[static_cast<uint8_t>(internal_event)]);
    }
  }
  //run timers
  _timer1.run(curTime);
  _internalTimer1.run(curTime);
  _internalTimer2.run(curTime);
   
  nextState = currentState;


  switch(currentState){
    case State::ENTRY:
      HSM_LOG("");
      _kiosk->_stateTick = 0;
      _kiosk->StInitializeEntryState();
      if( _kiosk->_coolerBldc ){
        nextState = State::WAITING_FOR_STABLE_BLOWERS;
      }
      else {
        nextState = State::MAIN;
      }
      break;

    case State::WAITING_FOR_STABLE_BLOWERS:
      {
        if( stateEntry ){
          // quick hack to make both exhaust blowers start together
          // normal startup logic remains unaffected, will proceed through
          // normal states as they reacxh stable start
          _kiosk->_coolerBlowerOneStarter->startMotorInIdle();
          if( _kiosk->_coolerBlowerTwoStarter ){
            _kiosk->_coolerBlowerTwoStarter->startMotorInIdle();
          }
        }

        MCT8329a_StateMachine * motorList[] = {
          _kiosk->_coolerBlowerOneStarter,
          _kiosk->_coolerBlowerTwoStarter,
          _kiosk->_mainBlowerStarter
        };
        static int curIndex = 0;
        if ( curIndex < 3  ){
          if (motorList[curIndex] && !motorList[curIndex]->motorRunningAndStable()){
            motorList[curIndex]->startMotorInIdle();
          }
          else{
            curIndex ++;
          }
        }
        else{
          nextState = State::MAIN;
          curIndex = 0;
        }
      }
      break;

    case State::MAIN:
      if(stateEntry){
        _kiosk->_stateTick = 0;
        _internalTimer1.disable();
        HSM_LOG("");
      }
      // process external events
      switch(event){
        case EventManager::Event::STATE_TICK:
          _kiosk->StInitializeMainTick();
          break;
        default:
          break;
      }
      switch(internal_event){
        // case ST_INITIALIZE_internalEventManager::Event::TICK:
        //   HSM_LOG("tick");
        //   _kiosk->StInitializeMainTick();
        //   // nextState = State::MAIN; 
        //   break;

        default:
          if ( Config::sr1Bd() ){
            // on main board _beanDrop and _beanSlideStepperGate control the same thing 
            // hope to eventually fully migrate to StepperGate objects
            if ( _kiosk->_heaterBypassStepperGate != nullptr &&
                 _kiosk->_heaterBypassStepperGate->getState() == StepperGate::GateState::CLOSED ){
              _kiosk->_heaterBypassStepperGate->execOK(StepperGate::OPEN);
            }
            if ( _kiosk->_beanSlideStepperGate->getState() == StepperGate::GateState::OPEN ){
              _kiosk->_beanSlideStepperGate->execOK(StepperGate::CLOSE);
            }
          }
          break;
      }  

      break;

    case State::EXIT:
      HSM_LOG("");
      // close bean drop just in case
      _kiosk->_beanDrop->execOK(BeanGate::CLOSE);
       
      //empty autobucket tray
      _kiosk->_bluLoader->sendCommand(BluLoader::Commands::EXIT_BEANS_FROM_TRAY);

      // set bypass to open (non bypassed)
      if (_kiosk->_heaterBypassStepperGate != nullptr){
        _kiosk->_heaterBypassStepperGate->execOK(StepperGate::OPEN);
      }
      //clean up
      _internalEventManager.clearAllEvents();
      //disable all timers
      _timer1.disable();
      _internalTimer1.disable();
      _internalTimer2.disable();

      nextState = State::ENTRY;
      break;
    
    default:
      break;
  }
  
  if (currentState != nextState){
    // just for logging
    stateEntry = true;
  }
  else {stateEntry = false;}

  currentState = nextState;

}
