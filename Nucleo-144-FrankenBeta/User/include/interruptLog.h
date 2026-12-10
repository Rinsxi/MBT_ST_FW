// ---------------------------------------------------------------------------
// interruptLog.h
//    
// Description: Collects a log of interrupt entries and exits.
//
// Created: 8/28/2015
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "delayTimer.h"


/* extern interrupt log print stack trace for use in hal layer */
extern "C" void interruptLogPrintStackTrace(const char * str);

/* Main-loop stall watch. SysTick calls stallMonitorSysTick(); the loop calls
   StallMonitor::feed(). A 5 s gap dumps the stack once, before the ~32 s
   watchdog reset. */
extern "C" void stallMonitorSysTick(uint32_t msp);

class StallMonitor {
public:
  static void start();
  static void feed();
  static void stop();
  static void logReport();
};

class InterruptLog {
public:
  enum Interrupt {
    SYSTICK = 0,
    TIMER_2,    // HW PWM channels (4x)
    TIMER_5,    // 1 usec
    TIMER_6,    // FW PWM channel
    UART_2,     // debug port
    UART_3,     // main port
    UART_4,     // RS-485 port
    UART_5,     // RS-485 port
    UART_7,     // RS-485 port
  };
  enum Event {
    ENTER = 0,
    EXIT  = 1
  };
  struct Record {
    uint32_t  time_us;
    Interrupt interrupt;
    Event     event;
  };

  InterruptLog();
  ~InterruptLog() {};

  // retrieve history
  //   side effects --
  //   a call to size() pauses the collection of records
  //   a call to getRecord with recordNum==size-1 resumes collection of records 
  int size();
  const Record* getRecord(int recordNum);

  // log event
  inline void logEvent(Interrupt interrupt, Event e) {
    uint32_t t = DelayTimer::time();
    if (!_paused) {
      if (_idx >= _kSize) {
        _idx = 0;
      }
      _log[_idx].time_us   = t;
      _log[_idx].interrupt = interrupt;
      _log[_idx].event     = e;
      _idx++;
    }
  }

  void printStackTrace(const char * str);

private:
  // constants
  static const int _kSize = 200;
  static const size_t _buffSize = 50;

  // contents
  static Record _log[_kSize];
  DelayTimer _delayTimer;

  // status
  bool _paused;
  int  _idx;
  uint32_t _stackBegin;
  uint32_t _stackEnd;
  uint32_t _stackPointer;
  char _writeBuffer[_buffSize];
};

