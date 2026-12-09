
// ---------------------------------------------------------------------------
// tachometer.cpp
//
// Description: tachometer driver
//
// Created: 2020-12-15
// ---------------------------------------------------------------------------




#include "tachometer.h"
#include "systemMonitor.h"


/*
 * Tachometer constructor
 * CoolerBlower tach:
 * with 100% duty cycle, max RPM for cooler blower is 12420 corresponding to 207hz.
 * We get 2 tach-signals for each rotation so max tach frequency that ST will see is 414hz.
 * with clock frequency of 45Khz ( 90Mhz/2000 , prescale=2000), this should fit into the 16 bit counter.
 * prescale of 2000 is chosen such that freq of 1 to 414hz lands in a 16 bit counter.
 * Ch1 of the timer12 is connected to a tachometer from cooler-blower.
 *
 */
Tachometer::Tachometer( Name tachName, TIM_HandleTypeDef * const counterHandle ) :
   _counterHandle(counterHandle)
{
   if(counterHandle){
     if( tachName == CoolerBlower )
     {
       __HAL_TIM_SET_PRESCALER(counterHandle, CaptureTimerPrescale);
       __HAL_TIM_SET_CLOCKDIVISION(counterHandle, TIM_CLOCKDIVISION_DIV4 );

       if( HAL_TIM_IC_Start_IT(counterHandle, TIM_CHANNEL_1) != HAL_OK )
       {
         g_sysMon->printf("%s Error starting capture timer\r", name() );
       }
     }
   }
}


/**
 *
 */
uint16_t Tachometer::getCCcounter( void )
{
  return uint16_t(__HAL_TIM_GET_COMPARE(_counterHandle,TIM_CHANNEL_1) );
}


/*
*
*/

void
Tachometer::tachPollTask()
{
  if( not _isRunning )
  {
    _freq = 0;
  }
  _isRunning   = false;
}

/*
*
*/

void Tachometer::tachISR()
{

  uint16_t currentCount = getCCcounter();
  uint16_t countDiff    = currentCount - _prevCount;


  if( countDiff )
  {
   _freq = RefClock/ countDiff;
  }
  else
  {
   _freq = 0;
  }

  _prevCount = currentCount;

  _isRunning   = true;
}
