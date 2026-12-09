#include "SmartTimer.h"

// #define SUBSTATE_HSM_LOG

#ifdef SUBSTATE_HSM_LOG
#include "systemMonitor.h"
#define HSM_LOG(...) g_sysMon->printf(__VA_ARGS__); g_sysMon->printf("\r")

#else
#define INIT_MONITOR 
#define HSM_LOG(...) //empty line
#endif

void SmartTimer::run(uint32_t curTime) {
  if(m_enabled){
    HSM_LOG("timer run: curTime: %d lastTime: %d", curTime, m_lastTime);
    uint32_t timeDiff;
    timeDiff = curTime - m_lastTime;

    if(timeDiff >= m_interval) {
      m_lastTime = curTime;
      // m_callback();
      HSM_LOG("event emitted: %d", _eventToEmit);
      _eventEmitter->emitEvent(_eventToEmit);

      //disable if one shot
      if (m_one_shot) {
          m_enabled = false;
      }
    } 
  }
  else {
    HSM_LOG("timer disabled");
  }
}

void SmartTimer::enable() {
  m_enabled = true;
}

void SmartTimer::disable() {
  m_enabled = false;
}
