#pragma once 

#include "SubStateMachines.h"
#include "StateMachineEvent.h"
#include "SmartTimer.h"


// Declare list of internal events in ST_RESET
class ST_RESET_internalEventManager : public EventManager {
public:
  enum class Event : uint8_t {
    NO_EVENT,
    INTERNAL_TIMEOUT1,
  };
  //necessary declaration because of
  //ST_RESET_internalEventManager::Event
  //namespace
  Event getEvent();

  ST_RESET_internalEventManager(){};
  ST_RESET_internalEventManager(RingBuffer * queue) : EventManager(queue) {};
};

// Define SmartTimer subclass that uses ST_RESET internal Events List
class ST_RESET_internalTimer : public SmartTimer {
public:
    ST_RESET_internalTimer(EventManager * eventManager ) : SmartTimer(eventManager){}

    void init(uint32_t interval, ST_RESET_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
      m_lastTime = curTime;
      m_interval = interval;
      _eventToEmit = static_cast<uint8_t>(eventToEmit);
      // m_callback = callback;
      m_one_shot = one_shot;
      m_enabled = true;
    } 
};

class ST_RESET_StateMachine : public SubStateMachine {
public:
    ST_RESET_StateMachine(RingBuffer * queue, Kiosk * kiosk) : SubStateMachine(queue){
      _kiosk = kiosk;
      currentState = State::ENTRY;
      nextState = currentState;
    };

    void run(EventManager::Event event, uint32_t curTime) override;  
    
    enum class State {
        ENTRY,
        WAITING,
        MAIN,
        EXIT
    };

private:
    Kiosk * _kiosk;
    
    State currentState;
    State nextState;
    
    ST_RESET_internalEventManager _internalEventManager = ST_RESET_internalEventManager(&_internalRingBuffer);
  
    SmartTimer _timer1 = SmartTimer(&_externalEventManager);
    ST_RESET_internalTimer _internalTimer1 = ST_RESET_internalTimer(&_internalEventManager);
};

