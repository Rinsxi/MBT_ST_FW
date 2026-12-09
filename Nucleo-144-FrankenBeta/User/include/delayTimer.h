// ---------------------------------------------------------------------------
// delayTimer.h
//    
// Description: Creates blocking time delays.
//
// Important: the delay may be short by < 1.0 usec.  This occurs because the 
//   class does not reset the timer.  It watches for timer edges spaced at 
//   1 usec, and the timing is likely to begin at some point between two edges.
//   Also important: this class in fact provides a _minimum_ delay.  The actual 
//   delay will be longer if a higher priority interrupt has control of the 
//   processor when the delay has expired.  We have to wait for the interrupt to
//   return before we can return from the delay() function.
//
// Created: 9/7/2015
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "stm32f4xx_hal.h"

class DelayTimer {
public:
  DelayTimer();
  ~DelayTimer() {};

  static void delay_us(uint32_t delay_us);
  void delay_ms(uint32_t delay_ms); 
  void mark() { _mark_us = time(); };

  // checkAfter_us() and checkAfter_ms() return false until the delta has been reached
  bool checkAfter_us(uint32_t delta_us);
  bool checkAfter_ms(uint32_t delta_ms);

  static uint32_t time() { return __HAL_TIM_GET_COUNTER(_timer); };
  int selftest();

  static uint32_t constexpr One_msec() {return 1000;}; // one tick = 1 usec
  static uint32_t constexpr millisecondsToMicroseconds(uint32_t ms) { return ms * 1000; };
  
  static uint32_t constexpr secondsToMilliseconds(uint32_t seconds) { return seconds * 1000; };
  /* this function has a limit of 4,200 seconds, due to the 32-bit overflow in microseconds */
  static uint32_t constexpr secondsToMicroseconds(uint32_t seconds) { return millisecondsToMicroseconds(secondsToMilliseconds(seconds)); };
  
  static uint32_t constexpr minutesToSeconds(uint32_t minutes) { return minutes * 60; };
  /* this function has a limit of 71 minutes, due to the 32-bit overflow in microseconds */
  static uint32_t constexpr minutesToMicroseconds(uint32_t minutes) { return secondsToMicroseconds(minutesToSeconds(minutes)); };


private:
  // all instances of the class use the same underlying timer
  uint32_t _mark_us;
  static TIM_HandleTypeDef* _timer;
  int testAfterCalc(uint32_t mark, uint32_t delta, uint32_t now, bool expected);
};

