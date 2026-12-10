// ---------------------------------------------------------------------------
// interruptLog.cpp
//    
// Created: 9/27/2015
// ---------------------------------------------------------------------------

#include "interruptLog.h"
#include <stdio.h>
#include <string.h>
#include "systemMonitor.h"

/* Stack boundaries come from the linker, and the two toolchains expose them
   differently: IAR publishes the CSTACK block via __section_begin/__section_end,
   GCC defines _sstack/_estack in STM32F429ZITX_FLASH.ld. */
#if defined(__ICCARM__)
  #pragma section = "CSTACK"
#else
extern uint32_t _estack;   // top of stack (initial SP)
extern uint32_t _sstack;   // bottom of stack
#endif


InterruptLog::Record InterruptLog::_log[];  

InterruptLog::InterruptLog()
  : _paused(false),
    _idx(0),
    _stackBegin(0),
    _stackEnd(0),
    _stackPointer(0),
    _writeBuffer{}
{
}

int InterruptLog::size() {
  _paused = true;
  return _kSize;
}

const InterruptLog::Record* InterruptLog::getRecord(int recordNum) {
  int i = (_idx + recordNum) % _kSize;
  const Record* r = &_log[i];
  if (recordNum == _kSize-1) {
    _paused = false;
  }
  return r;
}



void InterruptLog::printStackTrace(const char * str)
{
  extern UART_HandleTypeDef  huart2;
  
  /*  
      One possible scenario is that if interrupts are disabled while this 
      stack trace is called HAlTick wont get incremented
      and HAL_UART_Transmit might go into a spinlock but if we are printing
      this stack trace we likely have bigger issues anyways...
  */

  /* 
    transmit timeout is 2ms plenty of time for a a single byte at 115,200 bps 
    to finish
  */
  const uint32_t transmitTimeout = 2;
  uint32_t addy = 0;
  uint32_t stackValue = 0;
  
  /*  
      stack on STM32 goes from high address to low address
      Stack End is the upper boundary of our call stack, 
      and stack begin is the lower boundary. We will traverse
      from the stack pointer all the way to the upper boundary to
      get the contents of the call stack, we will also check stack
      pointer has not gone past the lower boundary (stack overflow).
  */
  // Stack grows downward on ARM: begin is the low address, end the initial SP.
#if defined(__ICCARM__)
  _stackBegin = (uint32_t)__section_begin("CSTACK");
  _stackEnd   = (uint32_t)__section_end("CSTACK");
#else
  _stackBegin = (uint32_t)&_sstack;
  _stackEnd   = (uint32_t)&_estack;
#endif
  _stackPointer = __get_MSP();

  /*  aborting any queued uart messages as this takes priority */
  HAL_UART_Abort(&huart2);

  /* check and warn of a stack overflow */
  if(_stackPointer < _stackBegin)
  {
    /* clear buffer */
    memset(_writeBuffer, 0, _buffSize);
    /* print if we have a stack overflow  */
    sprintf(_writeBuffer, "\nWARNING: Stack Overflow SP: %08lx\n", _stackPointer); 
    HAL_UART_Transmit(&huart2,(uint8_t *)_writeBuffer, _buffSize, transmitTimeout);
  }

  /* clear buffer and load with header warning  */
  memset(_writeBuffer, 0, _buffSize);
  sprintf(_writeBuffer, "\nWARNING: %s: ", str);
  HAL_UART_Transmit(&huart2,(uint8_t *)_writeBuffer, _buffSize, transmitTimeout);

  /* clear buffer */
  memset(_writeBuffer, 0, _buffSize);
  
  /* write contents of stack from sp to top of stack  */
  for(addy = _stackPointer; addy < (_stackEnd); (addy += 4))
  {
    stackValue = *((volatile uint32_t *)addy);

    /* expect address with space to be 9 chars */
    sprintf(_writeBuffer, "%08lx ", stackValue);

    /* print out stack memory */
    HAL_UART_Transmit(&huart2,(uint8_t *)_writeBuffer, 9, transmitTimeout);
    memset(_writeBuffer, 0, 9);
  }
  /* write a newline and complete */
  _writeBuffer[0] = '\n';
  HAL_UART_Transmit(&huart2,(uint8_t *)_writeBuffer, 1, transmitTimeout);
}



void interruptLogPrintStackTrace(const char * str)
{
  /* extern locally to reduce visibility */
  extern InterruptLog* g_interruptLog;

  if(g_interruptLog)
  {
    g_interruptLog->printStackTrace(str);
  }
}

// Fires well inside the IWDG window (prescaler 256, reload 0xfff, ~32 s)
// so the stack dump lands on the console before the reset.
static constexpr uint32_t kStallMs = 5000;

static volatile bool     stallArmed         = false;
static volatile bool     stallLatched       = false;
static volatile bool     stallReportPending = false;
static volatile uint32_t stallTickMs        = 0;
static volatile uint32_t stallLastFeedMs    = 0;
static volatile uint32_t stallGapMs         = 0;
static volatile uint32_t stallMsp           = 0;

extern "C" void stallMonitorSysTick(uint32_t msp)
{
  stallTickMs++;

  if (!stallArmed || stallLatched) {
    return;
  }

  uint32_t const gap = stallTickMs - stallLastFeedMs;
  if (gap < kStallMs) {
    return;
  }

  // Latch before the dump. The dump blocks in this SysTick, and a second
  // pass must not start another one.
  stallLatched       = true;
  stallGapMs         = gap;
  stallMsp           = msp;
  stallReportPending = true;

  interruptLogPrintStackTrace("Main loop stall");
}

void StallMonitor::start()
{
  stallLastFeedMs    = stallTickMs;
  stallGapMs         = 0;
  stallMsp           = 0;
  stallLatched       = false;
  stallReportPending = false;
  stallArmed         = true;
}

void StallMonitor::feed()
{
  stallLastFeedMs = stallTickMs;
  // A feed means the loop is running again. Leave the report pending so
  // logReport() can still announce the stall that just ended.
  stallLatched = false;
}

void StallMonitor::stop()
{
  stallArmed         = false;
  stallLatched       = false;
  stallReportPending = false;
}

void StallMonitor::logReport()
{
  if (!stallReportPending) {
    return;
  }
  stallReportPending = false;

  if (g_sysMon != nullptr) {
    g_sysMon->printf(MsgType::INFO,
                     "StallMonitor: main loop did not feed for %lu ms, MSP 0x%08lx\r",
                     static_cast<unsigned long>(stallGapMs),
                     static_cast<unsigned long>(stallMsp));
  }
}
