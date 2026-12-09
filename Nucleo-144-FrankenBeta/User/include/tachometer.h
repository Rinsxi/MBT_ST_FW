// ---------------------------------------------------------------------------
// tachometer.h
//
// Desription: tachometer (single pulse with a frequency proportional to
//                speed) driver
//
// Created: 2020-12-15
// ---------------------------------------------------------------------------

#pragma once

#include "constants.h"
#include "motor.h"

#include "hwPwm.h"

class Tachometer  {
  public:

    enum Name {
     CoolerBlower,
     NumTachometers,
    };

    Tachometer(Name const, TIM_HandleTypeDef * const );
    virtual ~Tachometer() {};

    uint16_t  getTachFreq( ){ return _freq;};

    char * name() {return "tachometer";};

  protected:

    void tachPollTask();
    void tachISR();


  private:

    volatile uint16_t _freq           {0};
    volatile bool     _isRunning      {false};
    volatile uint16_t _prevCount      {0};

    TIM_HandleTypeDef *
                      _counterHandle  {nullptr};

    uint16_t          getCCcounter( void );

    const uint32_t    CaptureTimerPrescale
                                      {2000};
    const uint32_t    CounterClock    {90 * 1000 * 1000};
    const uint32_t    RefClock        {CounterClock / CaptureTimerPrescale};

};

