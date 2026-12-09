#pragma once 

#include "SubStateMachines.h"
#include "StateMachineEvent.h"
#include "SmartTimer.h"
#include "BluCoolingTray.h"

// Declare list of internal events in ST_ROAST
class ST_ROAST_internalEventManager : public EventManager {
public:
  enum class Event : uint8_t {
    NO_EVENT,
    TICK,
    COOLING_TRAY_WAKE,
    COOLING_TRAY_RETRY_TIMER
  };
  //necessary declaration because of
  //ST_ROAST_internalEventManager::Event
  //namespace
  Event getEvent();

  ST_ROAST_internalEventManager(){};
  ST_ROAST_internalEventManager(RingBuffer * queue) : EventManager(queue) {};
};

// Define SmartTimer subclass that uses ST_ROAST internal Events List
class ST_ROAST_internalTimer : public SmartTimer {
public:
    ST_ROAST_internalTimer(EventManager * eventManager ) : SmartTimer(eventManager){}

    void init(uint32_t interval, ST_ROAST_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
      m_lastTime = curTime;
      m_interval = interval;
      _eventToEmit = static_cast<uint8_t>(eventToEmit);
      // m_callback = callback;
      m_one_shot = one_shot;
      m_enabled = true;
    } 
};

class ST_ROAST_StateMachine : public SubStateMachine {
public:
    ST_ROAST_StateMachine(RingBuffer * queue, Kiosk * kiosk) : SubStateMachine(queue){
      _kiosk = kiosk;
      currentState = State::ENTRY;
      nextState = currentState;
    };

    void run(EventManager::Event event, uint32_t curTime) override;  
    
    enum class State {
        ENTRY,
        LAUNCH_TIMER,
        MAIN,
        WAIT_FOR_COOLING_TRAY,
        EXIT
    };
    
    void ASTroast();

private:
    Kiosk * _kiosk;
    
    State currentState;
    State nextState;
   
    ST_ROAST_internalEventManager _internalEventManager = ST_ROAST_internalEventManager(&_internalRingBuffer);
  
    SmartTimer _timer1 = SmartTimer(&_externalEventManager);
    ST_ROAST_internalTimer _internalTimer1       = ST_ROAST_internalTimer(&_internalEventManager);
    // ST_ROAST_internalTimer _coolingTrayWakeTimer = ST_ROAST_internalTimer(&_internalEventManager);

};


