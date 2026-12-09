#ifndef SMART_TIMER
#define SMART_TIMER

#include <stm32f4xx_hal.h>
#include "StateMachineEvent.h"

class SmartTimer {
public:
    SmartTimer(EventManager * eventEmitter) : _eventEmitter(eventEmitter){
      m_enabled = false;
    };
    void init(uint32_t interval, EventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
      m_lastTime = curTime;
      m_interval = interval;
      _eventToEmit = static_cast<uint8_t>(eventToEmit);
      // m_callback = callback;
      m_one_shot = one_shot;
      m_enabled = true;
    }

    // void init(uint32_t interval, ST_RESET_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
    //   m_lastTime = curTime;
    //   m_interval = interval;
    //   _eventToEmit = static_cast<uint8_t>(eventToEmit);
    //   // m_callback = callback;
    //   m_one_shot = one_shot;
    //   m_enabled = true;
    // } 

    void run(uint32_t curTime);

    void enable();
    void disable();

protected:
    EventManager * _eventEmitter;
    uint8_t _eventToEmit;
    // uint32_t (*m_sys_timer)();
    uint32_t m_interval;
    bool m_repeat;
    bool m_one_shot;

    bool m_enabled;
    uint32_t m_lastTime;
};

#endif // SMART_TIMER
