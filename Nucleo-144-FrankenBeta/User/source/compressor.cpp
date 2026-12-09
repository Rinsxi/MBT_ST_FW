// --------------------------------------------------------------------------
//  Compressor.cpp
//
//  Description: air compressor for high pressure pneumatics system
//
//  Tate Mazer, 20 April 2022
//
// --------------------------------------------------------------------------
#include "kiosk.h"
#include "compressor.h"

Compressor::Compressor( Opto *compressorIsOff ):
    _compressorIsOff( compressorIsOff )
{};


void
Compressor::pollTask(){
  // read from compressor and update status
  _wasOn = _isOn;
  _isOn =  not _compressorIsOff->logic();

  // Rising Edge
  if( not _wasOn && _isOn ){
    _lastRisingEdgeS = _risingEdgeS;
    _risingEdgeS = _tick;
    _onCounterS = 0;
  }
  // Falling Edge
  else if( _wasOn && not _isOn){
    _onTimeS = _tick - _risingEdgeS;
  }
  
  if( _isOn ){
    ++_onCounterS;
  }
  ++_tick;
}

// Not currently used. Awaiting observed performance.
char * 
Compressor::logMsg(){

  if(_risingEdgeS - _lastRisingEdgeS <= Constants::safeCompressorPeriod_s(Config::id())
    && not _lastRisingEdgeS == 0
    && not _risingEdgeS == 0){
    return "FAILP";
  }
  else if(_onCounterS > Constants::safeCompressorOnTime_s(Config::id()) ){
    return "FAILO";
  }
  else{
    return "SAFE ";
  }
}

//eof