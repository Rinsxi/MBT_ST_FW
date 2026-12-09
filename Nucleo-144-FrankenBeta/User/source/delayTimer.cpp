// ---------------------------------------------------------------------------
// delayTimer.cpp
//
// Created: 9/7/2015
// ---------------------------------------------------------------------------

#include "delayTimer.h"
#include <stdio.h>   // for NULL
#include "halHandles.h"
#include "errorHandler.h"
//#include <iostream.h>

extern HalHandles*   g_halHandles;
extern ErrorHandler* g_errorHandler;


// initialize static member
TIM_HandleTypeDef* DelayTimer::_timer = NULL;

DelayTimer::DelayTimer() {
  if (_timer == NULL) {
    _timer = g_halHandles->delayTimerHandle;
    // start timer
    HAL_StatusTypeDef status;
    status = HAL_TIM_Base_Start(_timer);
    if (status != HAL_OK) {
      g_errorHandler->registerError(ErrorHandler::HAL_ERROR_STARTING_TIMER,
                                    __FILE__, __LINE__);
    }
  }
}

void DelayTimer::delay_us(uint32_t const delay_us) {
  // we may not write to or manipulate the timer since it's shared across
  //   the instances of the class
  // variables declared here are not shared; each instance of the class gets
  //   its own on the stack
  // this function may get interrupted so we can not apply exact equality
  //   conditions to the timer count; we have to use inequalities
  if (delay_us == 0) {
    return;
  }
  // depracated  // timer period is 2^32 usec = 1 hours, 11.5 min. Impose a max delay of one 
  // depracated  //  hour. This gives any higher priority interrupts 11.5 minutes to return 
  // depracated  //  before we can have a failure of the below algorithm.  (More than enough. 
  // depracated  //  If the system is starving the background loop for that long, watchdog will 
  // depracated  //  have long since been tripped.)
  // The original design has a fatal flaw that could a call to delay_us() to delay for one hour
  // It was a poorly thought out helper function. This is strange because the author understood
  // enough to write DelayTimer::CheckAfterUI() which is the correct way to use modular 
  // arithmetic to check for an expired time.
  // This uses that technique but also sets the max delay to 10ms, which is really way longer
  // then anyone should use a blocking delay
  // Todo: change the function to return an error whn trying to use an invalid delay time
  // Fox 2025-09-24
  uint32_t const maxDelay = 10 * 1000 * One_msec();  // 10s

  uint32_t delay_copy_us = (delay_us > maxDelay) ? maxDelay : delay_us;

  uint32_t startTime_us = __HAL_TIM_GET_COUNTER(_timer);
  uint32_t now_us {};
  do
  {
    now_us = __HAL_TIM_GET_COUNTER(_timer);

  } while( (now_us - startTime_us) < delay_copy_us );
}

void DelayTimer::delay_ms(uint32_t const delay_ms) {
  // 10ms enforced in delay_us
  this->delay_us(delay_ms * One_msec());
}


//
// checkAfter_us() and checkAfter_ms() return false until the delta time has elapsed
// since the mark()
//
bool DelayTimer::checkAfter_ms(uint32_t delta_ms) {
  return checkAfter_us(delta_ms*One_msec());
}


bool DelayTimer::checkAfter_us(uint32_t delta_us)
{ 
  uint32_t now_us = __HAL_TIM_GET_COUNTER(_timer);
  return ((now_us - _mark_us) >= delta_us);
}


int DelayTimer::testAfterCalc(uint32_t mark, uint32_t delta, uint32_t now, bool expected)
{
  bool response = ((now - mark) >= delta);

  if (response != expected) {
    //g_sysMon->printf("mark=%d + delta=%d compared against now=%d is %s\r",
    //                                    mark, delta, now, 
    //                                    ((now - mark) >= delta)?"true":"false");  
    return 1;
  }
  return 0;
}

int DelayTimer::selftest() {
  int errorCount = 0;
  // now comparisions.
                  //mark     //delta     //now
  // now comparisions.
  errorCount += testAfterCalc(0,4,0,false);
  errorCount += testAfterCalc(0,4,1,false);
  errorCount += testAfterCalc(0,4,2,false);
  errorCount += testAfterCalc(0,4,3,false);
  errorCount += testAfterCalc(0,4,4,true);
  errorCount += testAfterCalc(0,4,5,true);
  errorCount += testAfterCalc(0,4,0xfffffffd,true);
  errorCount += testAfterCalc(0,4,0xfffffffe,true);
  errorCount += testAfterCalc(0,4,0xffffffff,true);
  // now comparisions.
  errorCount += testAfterCalc(0,4,0,false);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xfffffff0,false);     // make sure there is no unsigned math issues/bad code
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xfffffff2,false);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xfffffff4,false);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xfffffff6,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xfffffff8,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xfffffffa,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xfffffffc,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xfffffffe,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xffffffff,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0x00000000,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0x00000001,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0x00000002,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0x80000000,true);
  errorCount += testAfterCalc(0xfffffff0,0x00000006, 0xffffffef,true);

  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0xfffffffc,false);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0xfffffffe,false);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0xffffffff,false);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0x00000000,false);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0x00000001,false);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0x00000002,false);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0x00000003,false);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0x00000004,true);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0x00000005,true);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0xffff0000,true);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0xfffffff5,true);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0xfffffff6,true);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0xfffffff8,true);
  errorCount += testAfterCalc(0xfffffffc,0x00000008, 0xfffffffb,true);

  errorCount += testAfterCalc(0x70000000,0x80000000, 0x70000000,false);
  errorCount += testAfterCalc(0x70000000,0x80000000, 0xefffffff,false);
  errorCount += testAfterCalc(0x70000000,0x80000000, 0xf0000000,true);
  errorCount += testAfterCalc(0x70000000,0x80000000, 0xffffffff,true);
  errorCount += testAfterCalc(0x70000000,0x80000000, 0x00000000,true);
  errorCount += testAfterCalc(0x70000000,0x80000000, 0x6fffffff,true);
 
  return(errorCount);
}

