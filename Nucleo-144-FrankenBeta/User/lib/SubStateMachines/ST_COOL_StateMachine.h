#pragma once

#include <cmath>
#include "SubStateMachines.h"
#include "StateMachineEvent.h"
#include "SmartTimer.h"
#include "units.h"


// Declare list of internal events in ST_COOL
class ST_COOL_internalEventManager : public EventManager {
public:
  enum class Event : uint8_t {
    NO_EVENT,
    BEAN_DROP_OPEN_TIMEOUT,
    BEAN_DROP_CLOSE_TIMEOUT,
    POLL_BEAN_COOLER_TEMP,
    DITHER_SPEED_COMMAND,
    TRAY_TEMP_ABOVE_TARGET,
    BEANS_COOLED,
    STATE_TIMEOUT,
    TICK,
  };
  //necessary declaration because of
  //ST_COOL_internalEventManager::Event
  //namespace
  Event getEvent();
  bool emitEvent(Event eventToEmit);

  ST_COOL_internalEventManager(){};
  ST_COOL_internalEventManager(RingBuffer * queue) : EventManager(queue) {};
};

// Define SmartTimer subclass that uses ST_COOL internal Events List
class ST_COOL_internalTimer : public SmartTimer {
public:
  ST_COOL_internalTimer(EventManager * eventManager ) : SmartTimer(eventManager){}

  void init(uint32_t interval, ST_COOL_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
    m_lastTime = curTime;
    m_interval = interval;
    _eventToEmit = static_cast<uint8_t>(eventToEmit);
    // m_callback = callback;
    m_one_shot = one_shot;
    m_enabled = true;
  } 
};

class ST_COOL_StateMachine : public SubStateMachine {
public:
  ST_COOL_StateMachine(RingBuffer * queue, Kiosk * kiosk) : SubStateMachine(queue){
    _kiosk = kiosk;
    currentState = State::ENTRY;
    nextState = currentState;
  };

  void run(EventManager::Event event, uint32_t curTime) override;  

  enum class State {
    ENTRY,
    DROP_BEANS, 
    BEAN_TEMP_RISING,
    COOL_BEANS,
    COOL_BEANS_IN_DRUM,
    EXIT
  };

  float getCoolingTargetTempC(){ return _coolingTargetTempC; }

private:
  Kiosk * _kiosk;

  bool stateEntry {true};
  float _coolingTargetTempC {0};
  static constexpr float _safeCoolInDrumBeanTempC {Units::degFtoC(180.0f)};
  static constexpr float _beanDropMinCoolerRiseC {Units::deltaFtoC(10.0f)};
  float _currentCoolerTemp {0};
  float _coolerTempBeforeBeanDropC {0};
  float _peakCoolerTempAfterBeanDropC {0};
  float _beanProbeTemp {NAN};
  bool _coolInDrumComplete {false};
  bool _minimumCoolingDwellRequired {false};
  uint32_t _coolStartTime;
  State currentState;
  State nextState;

  void entrySubState();
  void mainSubState();

  float getAmbientOffsetTargetC();
  float getFixedTempTargetC();
  bool beanDropDetected() const;
  ST_COOL_internalEventManager _internalEventManager = ST_COOL_internalEventManager(&_internalRingBuffer);

  SmartTimer _timer1 = SmartTimer(&_externalEventManager);
  ST_COOL_internalTimer _internalTimer1 = ST_COOL_internalTimer(&_internalEventManager);
  ST_COOL_internalTimer _internalTimer2 = ST_COOL_internalTimer(&_internalEventManager);
  ST_COOL_internalTimer _internalTimer3 = ST_COOL_internalTimer(&_internalEventManager);

};


