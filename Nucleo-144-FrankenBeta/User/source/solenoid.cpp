// ---------------------------------------------------------------------------
// solenoid.cpp
//    
// Description: Contains the Solenoid class.
//
// Created: 2/3/2020
// ---------------------------------------------------------------------------

#include "systemMonitor.h"
#include "constants.h"
#include "solenoid.h"


#define SD_DEBUG

Solenoid::Solenoid(DigitalOutput * sol) : Solenoid(sol, Constants::solenoidSettleTime_ms(Config::id())) { }


Solenoid::Solenoid(DigitalOutput * sol, uint32_t settle_ms) : 
                                                _valve(sol),
                                                _settle_ms(settle_ms) { _timer.mark(); }

Solenoid::~Solenoid() { }


void Solenoid::valveOpen() {
  if (NULL == _valve) {
    g_sysMon->printf( "SOLENOID:NULL\r");
  }
  else {
    _valve->on();
  }
  _set = OPENING;
  _timer.mark();  // set timer for duration check
#ifdef SD_DEBUG
  g_sysMon->printf( "[Solenoid :Open]\r");
#endif
}


void Solenoid::valveClose()
{
  if(NULL == _valve) {
    g_sysMon->printf( "SOLENOID:NULL\r");
  }
  else {
    _valve->off();
  }
  _set = CLOSEING;
  _timer.mark();    // restartTimer for settling delay
#ifdef SD_DEBUG
  g_sysMon->printf( "[Solenoid :Close]\r");
#endif
}


void Solenoid::timeCheckValveClose(uint32_t duration_ms) 
{
  if (  (OPENING == _set ) 
     || (OPENED == _set) ) {
    if ( _timer.checkAfter_ms(duration_ms) )
    {
      valveClose();
#ifdef SD_DEBUG
      g_sysMon->printf( "[Solenoid:after %dmS]\r", duration_ms);
#endif
    }
  }
}

//
//---- state query
//
Solenoid::SOL_STATES Solenoid::open()
{
  if (  (0 == _settle_ms)
     ||  _timer.checkAfter_ms(_settle_ms) ) {
    if (OPENING == _set) {
     _set = OPENED;
    }
    else if (CLOSEING == _set) {
      _set = CLOSED;
    } 
  }
  return (_set);
}

//eof
