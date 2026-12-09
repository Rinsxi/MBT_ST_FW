
#pragma once 

#include "SubStateMachines.h"
#include "StateMachineEvent.h"
#include "SmartTimer.h"


// Declare list of internal events in ST_INITIALIZE
class ST_INITIALIZE_internalEventManager : public EventManager {
public:
  enum class Event : uint8_t {
    NO_EVENT,
    TICK,
    COOLER_BLOWER_STABLE,
    CHECK_MOTOR_STATUS
  };
  //necessary declaration because of
  //ST_INITIALIZE_internalEventManager::Event
  //namespace
  Event getEvent();
  bool emitEvent(Event eventToEmit);

  ST_INITIALIZE_internalEventManager(){};
  ST_INITIALIZE_internalEventManager(RingBuffer * queue) : EventManager(queue) {};
};

// Define SmartTimer subclass that uses ST_INITIALIZE internal Events List
class ST_INITIALIZE_internalTimer : public SmartTimer {
public:
    ST_INITIALIZE_internalTimer(EventManager * eventManager ) : SmartTimer(eventManager){}

    void init(uint32_t interval, ST_INITIALIZE_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
      m_lastTime = curTime;
      m_interval = interval;
      _eventToEmit = static_cast<uint8_t>(eventToEmit);
      // m_callback = callback;
      m_one_shot = one_shot;
      m_enabled = true;
    } 
};

class ST_INITIALIZE_StateMachine : public SubStateMachine {
public:
    ST_INITIALIZE_StateMachine(RingBuffer * queue, Kiosk * kiosk) : SubStateMachine(queue){
      _kiosk = kiosk;
      currentState = State::ENTRY;
      nextState = currentState;
    };

    void run(EventManager::Event event, uint32_t curTime) override;  
    
    enum class State {
        ENTRY,
        WAITING_FOR_STABLE_BLOWERS,
        MAIN,
        EXIT
    };

private:
    uint32_t _coolerBlowerRetryCount {0};
    uint32_t _maxCoolerBlowerRetries {2};
    Kiosk * _kiosk;
    
    bool stateEntry {true};
    State currentState;
    State nextState;

    
   
    ST_INITIALIZE_internalEventManager _internalEventManager = ST_INITIALIZE_internalEventManager(&_internalRingBuffer);
  
    SmartTimer _timer1 = SmartTimer(&_externalEventManager);
    ST_INITIALIZE_internalTimer _internalTimer1 = ST_INITIALIZE_internalTimer(&_internalEventManager);
    ST_INITIALIZE_internalTimer _internalTimer2 = ST_INITIALIZE_internalTimer(&_internalEventManager);

};


