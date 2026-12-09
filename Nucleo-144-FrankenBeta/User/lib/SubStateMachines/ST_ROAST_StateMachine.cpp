#include "ST_ROAST_StateMachine.h"
#include "StateMachineEvent.h"
#include "kiosk.h"
#include "systemMonitor.h"

// #define SUBSTATE_HSM_LOG

#ifdef SUBSTATE_HSM_LOG

namespace{
  // these must match the order defined in the header file
  char const * const _StateNameStr[]{
    "ENTRY",
    "LAUNCH_TIMER",
    "MAIN",
    "WAIT_4_TRAY",
    "EXIT"
  };

}

#define HSM_LOG(...) \
do {  \
  g_sysMon->printf("ROAST:%s : ",_StateNameStr[static_cast<uint8_t>(currentState)]);\
  g_sysMon->printf(__VA_ARGS__);                                                     \
  g_sysMon->printf("\r");                                                            \
} while(false)

#else
#define HSM_LOG(...) //empty line 
#endif



ST_ROAST_internalEventManager::Event ST_ROAST_internalEventManager::getEvent(){
return static_cast<Event>(_queuePtr->getValue());
}

void ST_ROAST_StateMachine::run(EventManager::Event event, uint32_t curTime){
  // first process top level external events
  // in the event that external process triggers STATE_FINISHED, go directly to Exit

  if (event == EventManager::Event::STATE_FINISHED) { currentState = State::EXIT; };

  // internal event checkers here
  ST_ROAST_internalEventManager::Event internal_event = ST_ROAST_internalEventManager::Event::NO_EVENT; 
  //external events take priority over internal events
  if(event == EventManager::Event::NO_EVENT){
    internal_event = _internalEventManager.getEvent();
    if (internal_event != ST_ROAST_internalEventManager::Event::NO_EVENT){
      HSM_LOG(" internal_event: %d", static_cast<uint8_t>(internal_event));
    }
  }
  
  static bool transition = true; //just for logging
  //run timers
  _timer1.run(curTime);
  _internalTimer1.run(curTime);
  // _coolingTrayWakeTimer.run(curTime);
   
  nextState = currentState;

  switch(currentState){
    case State::ENTRY:
      HSM_LOG("");
      _kiosk->_stateTick = 0;

      // only reset main blower chip if roast error shows problem
      _kiosk->_mainBlowerStarter->setAdditionalChipFreezeConditions( [&]() -> bool { 
        return std::abs(_kiosk->_roastLimiter->getTarget()-_kiosk->_roastLimiter->tempC()) > Units::deltaCtoF(5.0);
      });

      _kiosk->StRoastEntryState();
      nextState = State::LAUNCH_TIMER;
      break;

    case State::LAUNCH_TIMER:
      HSM_LOG("");
      // _internalTimer1.init(1000  * millisecond, ST_ROAST_internalEventManager::Event::TICK, curTime, false); //repeating timer
      // _coolingTrayWakeTimer.init(5000 * millisecond, ST_ROAST_internalEventManager::Event::COOLING_TRAY_WAKE, curTime);

      nextState = State::MAIN;
      break;

    case State::MAIN:
      if(transition)
      {
        HSM_LOG("");
        transition = false;
        /* Reset State Tick upon entering MAIN state for the first time */
        _kiosk->_stateTick = 0;
        _kiosk->_lastRoastSetPoint = 10000.0;
        _kiosk->_roastCurveRising = false;
      }
      //respond to external events
      switch(event){
        case EventManager::Event::STATE_TICK:
          _kiosk->StRoastMainTick();
          // update aircontroller setpoint
          _kiosk->_airController->targetControl(TargetMode::Normal, _kiosk->_inletPID->getOutput()); 
          this->ASTroast();
          break;
        case EventManager::Event::WAITING_FOR_COOLING_TRAY:
          // activate cooling tray
          if ( _kiosk->_bluCoolingTrayStepperGate ){
            // turn off roast system while waiting
            _internalTimer1.init(5000  * millisecond, ST_ROAST_internalEventManager::Event::COOLING_TRAY_RETRY_TIMER, curTime, false); //repeating timer
            _kiosk->_temperatureControlOff();
            _kiosk->_heater->setHeaterState(Heater::HeaterState::Off);
            _kiosk->_airController->setEnable(false);
            _kiosk->_mainBlower->setSpeed(Constants::COOL_ENTRY_MAIN_BLOWER_PWM(Config::id()), true);

            // bypass close prevents light beans from flying through bypass
            _kiosk->_bypass->goToPosition( _kiosk->_bypass->closedPos() );

            _kiosk->_bluCoolingTrayStepperGate->goToHomePosition();

          } else {
            _kiosk->_mainBlower->setSpeed(Constants::COOL_ENTRY_MAIN_BLOWER_PWM(Config::id()), true);
            _kiosk->Cool_Event();
          }

          nextState = State::WAIT_FOR_COOLING_TRAY;
          break;

        default:
          // responds to internal events
          switch(internal_event){
            // case ST_ROAST_internalEventManager::Event::TICK:
            //   HSM_LOG("tick");
            //   _kiosk->StRoastMainTick();
            //   // nextState = State::MAIN; 
            //   break;

            default:
              break;
      }  
          break;
      }


      break;

    case State::WAIT_FOR_COOLING_TRAY:
      switch (internal_event){
        case ST_ROAST_internalEventManager::Event::COOLING_TRAY_RETRY_TIMER:
          if ( _kiosk->_bluCoolingTrayStepperGate != nullptr ){
            _kiosk->_bluCoolingTrayStepperGate->goToHomePosition();
          }
          /* Keep the end-of-roast full blower while the tray retries home. */
          _kiosk->_mainBlower->setSpeed(Constants::COOL_ENTRY_MAIN_BLOWER_PWM(Config::id()), false);
          //trigger cool beans in drum alarm
          g_sysMon->event( MsgType::AST, EventID::CoolBeansInDrum, true, 0);
          break;
        default:
          break;
      }
      // transition to cool once tray is ready
      if ( _kiosk->_bluCoolingTrayStepperGate ){
        if ( _kiosk->_bluCoolingTrayStepperGate->getTrayStatus() == BluCoolingTray::BluTrayStatus::Ready ){
          _kiosk->Cool_Event();
          //clear alarm
          g_sysMon->event( MsgType::AST, EventID::CoolBeansInDrum, false, 0);
        }
      } 

      break;

    case State::EXIT:

      HSM_LOG("");
      //clean up
      _internalEventManager.clearAllEvents();
      //disable all timers
      _timer1.disable();
      _kiosk->_mainBlowerStarter->resetAdditionalFreezeConditions();
      // _internalTimer1.disable();
      // _coolingTrayWakeTimer.disable();

      nextState = State::ENTRY;
      break;
    
    default:
      break;
  }
  
  // non state based internal event responses here
  switch(internal_event)
  {
    default:
    {
      /* do nothing */
      break;
    }
  }

  // non state based external event responses here
  switch(event)
  {
    case EventManager::Event::STATE_TICK:
    {
      /* nothing to do */

      break;
    }

    default:
    {
      /* do nothing */
      break;
    }
  }  

  if (currentState != nextState){
    // just for logging
    transition = true;
  }

  currentState = nextState;

}


void ST_ROAST_StateMachine::ASTroast(){
  // g_sysMon->event( MsgType::AST, EventID::MainBlowerVFD, not _kiosk->_mainBlower->isMotorHealthy(), 0 );
}
