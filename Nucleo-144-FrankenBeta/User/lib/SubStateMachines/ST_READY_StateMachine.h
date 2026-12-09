
#pragma once 

#include "SubStateMachines.h"
#include "StateMachineEvent.h"
#include "SmartTimer.h"


// Declare list of internal events in ST_READY
class ST_READY_internalEventManager : public EventManager {
public:
  enum class Event : uint8_t {
    NO_EVENT,
    TRAY_HOT,
    TRAY_COOLED,
    SLEEP_BYPASS,
  };

  //necessary declaration because of
  //ST_READY_internalEventManager::Event
  //namespace
  Event getEvent();
  bool emitEvent(Event eventToEmit);

  ST_READY_internalEventManager(){};
  ST_READY_internalEventManager(RingBuffer * queue) : EventManager(queue) {};
};

// Define SmartTimer subclass that uses ST_READY internal Events List
class ST_READY_internalTimer : public SmartTimer {
public:
    ST_READY_internalTimer(EventManager * eventManager ) : SmartTimer(eventManager){}

    void init(uint32_t interval, ST_READY_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
      m_lastTime = curTime;
      m_interval = interval;
      _eventToEmit = static_cast<uint8_t>(eventToEmit);
      // m_callback = callback;
      m_one_shot = one_shot;
      m_enabled = true;
    } 
};

class ST_READY_StateMachine : public SubStateMachine {
public:
    ST_READY_StateMachine(RingBuffer * queue, Kiosk * kiosk) : SubStateMachine(queue){
      _kiosk = kiosk;
      currentState = State::ENTRY;
      nextState = currentState;
    };

    void run(EventManager::Event event, uint32_t curTime) override;  
    
    enum class State {
        ENTRY,
        COOL_TRAY,
        HOT_TRAY,
        EXIT
    };

private:
    Kiosk * _kiosk;
    
    State currentState;
    State nextState;

    float _beanCoolerTempC;
   
    ST_READY_internalEventManager _internalEventManager = ST_READY_internalEventManager(&_internalRingBuffer);
  
    SmartTimer _timer1 = SmartTimer(&_externalEventManager);
    static const uint32_t NUM_TIMERS {1};

    ST_READY_internalTimer _internalTimerList[NUM_TIMERS] {
      ST_READY_internalTimer(&_internalEventManager),
    };

};


