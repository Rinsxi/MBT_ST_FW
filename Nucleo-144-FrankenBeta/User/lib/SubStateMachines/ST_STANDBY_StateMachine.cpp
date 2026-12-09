#include "ST_STANDBY_StateMachine.h"
// #include "ST_RESET_StateMachine.h"
#include "StateMachineEvent.h"
#include "kiosk.h"
#include "systemMonitor.h"

// #define SUBSTATE_HSM_LOG

#ifdef SUBSTATE_HSM_LOG
#define HSM_LOG(...) g_sysMon->printf(__VA_ARGS__); g_sysMon->printf("\r")

#else
#define INIT_MONITOR 
#define HSM_LOG(...) //empty line 
#endif

ST_STANDBY_internalEventManager::Event ST_STANDBY_internalEventManager::getEvent(){
return static_cast<Event>(_queuePtr->getValue());
}

void ST_STANDBY_StateMachine::run(EventManager::Event event, uint32_t curTime){
  // in the event that external process triggers STATE_FINISHED, go directly to Exit
  if (event == EventManager::Event::STATE_FINISHED) { currentState = State::EXIT; };

  ST_STANDBY_internalEventManager::Event internal_event = ST_STANDBY_internalEventManager::Event::NO_EVENT; 
  //external events take priority over internal events
  if(event == EventManager::Event::NO_EVENT){
    internal_event = _internalEventManager.getEvent();
    if (internal_event != ST_STANDBY_internalEventManager::Event::NO_EVENT){
      HSM_LOG("internal_event");
      HSM_LOG("%d \r",static_cast<uint8_t>(internal_event));
    }
  }

  //run timers
  _timer1.run(curTime);
  
  nextState = currentState;
  
  switch(currentState){
    case State::ENTRY:
        HSM_LOG("standby ENTRY\r");
        if (_kiosk->_heaterBypassStepperGate){
          _kiosk->_heaterBypassStepperGate->setHoldingMode(false);//release motor
        }
        _kiosk->_bypass->deInit();
        _kiosk->_highVoltage->state(HighVoltage::Standby);
        _kiosk->_heater->setHeaterState(Heater::HeaterState::Off);
        
        
        _kiosk->logTCretries();

        _kiosk->_stateTick = 0;
        nextState = State::LAUNCH_TIMER;
      break;

    case State::LAUNCH_TIMER:
      HSM_LOG("standby LAUNCH_TIMER\r");
      _internalTimer1.init(15000 * millisecond, ST_STANDBY_internalEventManager::Event::TIMEOUT1, curTime);
      _internalTimer2.init(1000  * millisecond, ST_STANDBY_internalEventManager::Event::TICK, curTime, false); //repeating timer
      nextState = State::MAIN;
      break;

    case State::MAIN:
      _internalTimer1.run(curTime);
      _internalTimer2.run(curTime);
      HSM_LOG("standby MAIN\r");
      switch(internal_event){
        case(ST_STANDBY_internalEventManager::Event::TIMEOUT1):
          HSM_LOG("standby MAIN timeout1\r");
          _kiosk->_highVoltage->state(HighVoltage::MotorPowerPossible);
          break;
        case(ST_STANDBY_internalEventManager::Event::TICK):
          break;
        default:
          break;
      }
      break;


    case State::EXIT:
      HSM_LOG("standby EXIT\r");
      // HSM_LOG("Entry:Exit");
      //clean up
      _internalEventManager.clearAllEvents();
      //disable all timers
      _timer1.disable();
      _internalTimer1.disable();
      _internalTimer2.disable();
      if (_kiosk->_heaterBypassStepperGate){
        _kiosk->_heaterBypassStepperGate->setHoldingMode(true);//hold motor
      }
      nextState = State::ENTRY;
      break;
  }
  
  currentState = nextState;

}
