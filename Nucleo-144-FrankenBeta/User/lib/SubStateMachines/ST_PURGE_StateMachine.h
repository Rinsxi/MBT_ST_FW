#pragma once 

#include "SubStateMachines.h"
#include "StateMachineEvent.h"
#include "SmartTimer.h"


// Declare list of internal events in ST_PURGE
class ST_PURGE_internalEventManager : public EventManager {
public:
  enum class Event : uint8_t {
    NO_EVENT,
    TICK,
    COOLING_TRAY_TIMEOUT,
    TRAY_READY,
    TRIGGER_DRUM_AG,
    REVERSE_DRUM_AG,
    STOP_DRUM_AG,
    SLOW_BLOWER,
    BEAN_CLEAR_TIMEOUT
  };
  //necessary declaration because of
  //ST_PURGE_internalEventManager::Event
  //namespace
  Event getEvent();
  bool emitEvent(Event eventToEmit);

  ST_PURGE_internalEventManager(){};
  ST_PURGE_internalEventManager(RingBuffer * queue) : EventManager(queue) {};
};

// Define SmartTimer subclass that uses ST_PURGE internal Events List
class ST_PURGE_internalTimer : public SmartTimer {
public:
    ST_PURGE_internalTimer(EventManager * eventManager ) : SmartTimer(eventManager){}

    void init(uint32_t interval, ST_PURGE_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
      m_lastTime = curTime;
      m_interval = interval;
      _eventToEmit = static_cast<uint8_t>(eventToEmit);
      // m_callback = callback;
      m_one_shot = one_shot;
      m_enabled = true;
    } 
};

class ST_PURGE_StateMachine : public SubStateMachine {
public:
  ST_PURGE_StateMachine(RingBuffer * queue, Kiosk * kiosk) : SubStateMachine(queue){
    _kiosk = kiosk;
    currentState = State::ENTRY;
    nextState = currentState;
  };

  void run(EventManager::Event event, uint32_t curTime) override;  

  enum class State {
      ENTRY,
      BEANS_DROPPING,
      EXIT
  };
  
  State getInternalState(){
    return currentState;
  };

  void dropBeans();

private:
  Kiosk * _kiosk;
  State currentState;
  State nextState;

  bool _stateEntry {true};
  /* Cool's bean drop must not replace the full-speed blower command. */
  bool _preserveMainBlowerSpeed {false};
 
  ST_PURGE_internalEventManager _internalEventManager = ST_PURGE_internalEventManager(&_internalRingBuffer);

  SmartTimer _timer1 = SmartTimer(&_externalEventManager);

  static const uint32_t NUM_TIMERS {3};

  ST_PURGE_internalTimer _internalTimerList[NUM_TIMERS] {
    ST_PURGE_internalTimer(&_internalEventManager),
    ST_PURGE_internalTimer(&_internalEventManager),
    ST_PURGE_internalTimer(&_internalEventManager)
  };

};


