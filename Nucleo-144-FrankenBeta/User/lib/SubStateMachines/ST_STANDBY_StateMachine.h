#pragma once 

#include "SubStateMachines.h"
#include "StateMachineEvent.h"
#include "SmartTimer.h"


// Declare list of internal events in ST_STANDBY
class ST_STANDBY_internalEventManager : public EventManager {
public:
  enum class Event : uint8_t {
    NO_EVENT,
    TIMEOUT1,
    TICK
  };
  //necessary declaration because of
  //ST_STANDBY_internalEventManager::Event
  //namespace
  Event getEvent();

  ST_STANDBY_internalEventManager(){};
  ST_STANDBY_internalEventManager(RingBuffer * queue) : EventManager(queue) {};
};

// Define SmartTimer subclass that uses ST_STANDBY internal Events List
class ST_STANDBY_internalTimer : public SmartTimer {
public:
    ST_STANDBY_internalTimer(EventManager * eventManager ) : SmartTimer(eventManager){}

    void init(uint32_t interval, ST_STANDBY_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
      m_lastTime = curTime;
      m_interval = interval;
      _eventToEmit = static_cast<uint8_t>(eventToEmit);
      // m_callback = callback;
      m_one_shot = one_shot;
      m_enabled = true;
    } 
};

class ST_STANDBY_StateMachine : public SubStateMachine {
public:
    ST_STANDBY_StateMachine(RingBuffer * queue, Kiosk * kiosk) : SubStateMachine(queue){
      _kiosk = kiosk;
      currentState = State::ENTRY;
      nextState = currentState;
    };

    void run(EventManager::Event event, uint32_t curTime) override;  
    
    enum class State {
        ENTRY,
        LAUNCH_TIMER,
        MAIN,
        IDLE,
        EXIT
    };

private:
    Kiosk * _kiosk;
    
    State currentState;
    State nextState;
    
    ST_STANDBY_internalEventManager _internalEventManager = ST_STANDBY_internalEventManager(&_internalRingBuffer);
  
    SmartTimer _timer1 = SmartTimer(&_externalEventManager);
    ST_STANDBY_internalTimer _internalTimer1 = ST_STANDBY_internalTimer(&_internalEventManager);
    ST_STANDBY_internalTimer _internalTimer2 = ST_STANDBY_internalTimer(&_internalEventManager);
};

