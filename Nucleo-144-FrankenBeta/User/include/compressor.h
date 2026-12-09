// --------------------------------------------------------------------------
//  compressor.h
//
//  Description: air compressor for high pressure pneumatics system
//
//  Tate Mazer, 20 April 2022
//
// --------------------------------------------------------------------------

#pragma once
#include "opto.h"

class Compressor : Subsystem {
  public:

    Compressor( Opto *compressorIsOff);
    ~Compressor(){};

    // Called once a second
    void pollTask();

    char * logMsg();

    bool isOn(){ return _isOn; };

    // Last completed on-time duration, in seconds
    int getOnTimeS(){ return _onTimeS > 999 ? 999 : _onTimeS; };

  private:
    Opto         *_compressorIsOff;

    bool        _isOn  {false};
    bool        _wasOn {false}; // previous "isOn" value, to track transitions
    int         _onTimeS {0};
    int         _risingEdgeS {0};
    int         _lastRisingEdgeS {0};
    int         _onCounterS {0};
    int         _tick {0};

};