#pragma once 

#include "SubStateMachines.h"
#include "StateMachineEvent.h"
#include "SmartTimer.h"


// Declare list of internal events in ST_PREHEAT
class ST_PREHEAT_internalEventManager : public EventManager {
public:
  enum class Event : uint8_t {
    NO_EVENT,
    TIMEOUT1,
    TIMEOUT2,
    INLET_HEATING_TIMEOUT,
    TICK,
    DRUM_ABOVE_SETPOINT,
    DRUM_BELOW_SETPOINT,
    INLET_ABOVE_SETPOINT,
    INLET_BELOW_SETPOINT,
    ROAST_CURVE_RECEIVED,
    ROAST_CURVE_TIMEOUT,
    MAIN_BLOWER_STABLE,
    MAIN_BLOWER_TIMEOUT,
    MAIN_BLOWER_SLEEP_TIMEOUT,
    MAIN_BLOWER_WAKE_TIMEOUT,
    NEW_VIN_MEASUREMENT,
    BYPASS_MOVEMENT_COMPLETE,
    MAIN_BLOWER_SPEED_CHANGE_FINISHED
  };
  //necessary declaration because of
  //ST_PREHEAT_internalEventManager::Event
  //namespace
  Event getEvent();
  bool emitEvent(Event eventToEmit);

  ST_PREHEAT_internalEventManager(){};
  ST_PREHEAT_internalEventManager(RingBuffer * queue) : EventManager(queue) {};
};

// Define SmartTimer subclass that uses ST_PREHEAT internal Events List
class ST_PREHEAT_internalTimer : public SmartTimer {
public:
    ST_PREHEAT_internalTimer(EventManager * eventManager ) : SmartTimer(eventManager){}

    void init(uint32_t interval, ST_PREHEAT_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
      m_lastTime = curTime;
      m_interval = interval;
      _eventToEmit = static_cast<uint8_t>(eventToEmit);
      // m_callback = callback;
      m_one_shot = one_shot;
      m_enabled = true;
    } 
};


class ST_PREHEAT_StateMachine : public SubStateMachine {
public:
  ST_PREHEAT_StateMachine(RingBuffer * queue, Kiosk * kiosk) : SubStateMachine(queue){
    _kiosk = kiosk;
    currentState = State::ENTRY;
    nextState = currentState;
  };

  void run(EventManager::Event event, uint32_t curTime) override;  

  void AST_bypass(const int deltaTempFdeg );

  enum class State {
      ENTRY,
      WAITING_FOR_STABLE_MAIN_BLOWER,
      WAITING_FOR_ROAST_CURVE,
      HEATING_DRUM_AND_INLET,
      HEATING_INLET,
      HEATING_DRUM,
      ROAST_READY,
      EXIT
  };
  
  State getInternalState(){
    return currentState;
  };

  bool toggleLogging(void)
  {
    _toggleLogging = !_toggleLogging;
    return _toggleLogging;
  }

private:
  Kiosk * _kiosk;
  State currentState;
  State nextState;
  bool _toggleLogging {true};
  uint32_t _loggingCounter {0};

  // float inletTempC {0.0};
  bool heatStarted {false};
  bool _stateEntry {true};
  bool _bypassMovementComplete{false};
  bool _mainBlowerSpeedDelayActive{false};

  void entrySubState();
  void mainSubState();
  void confirmExhaustBldcHealth();
 
  // set inlet setpoint based on final roast temp
  void updateInletSetpoint( int boostTempF = 0 );
  ST_PREHEAT_internalEventManager _internalEventManager = ST_PREHEAT_internalEventManager(&_internalRingBuffer);

  SmartTimer _timer1 = SmartTimer(&_externalEventManager);
  ST_PREHEAT_internalTimer _internalTimer1 = ST_PREHEAT_internalTimer(&_internalEventManager);
  ST_PREHEAT_internalTimer _internalTimer2 = ST_PREHEAT_internalTimer(&_internalEventManager);
  ST_PREHEAT_internalTimer _internalTimer3 = ST_PREHEAT_internalTimer(&_internalEventManager);
  ST_PREHEAT_internalTimer _internalTimer4 = ST_PREHEAT_internalTimer(&_internalEventManager);
  ST_PREHEAT_internalTimer _internalTimer5 = ST_PREHEAT_internalTimer(&_internalEventManager);

};


