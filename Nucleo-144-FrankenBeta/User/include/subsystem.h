// ---------------------------------------------------------------------------
// subsystem.h
//    
// Description: Generic base class for expected elements.
//
// Created: 12/11/2019
// ---------------------------------------------------------------------------

#pragma once

#include "delayTimer.h"

class Subsystem {
public:
  Subsystem(char * const name = "" );
  ~Subsystem() {};

// Standard Constants
  enum SS_Returns {
    SS_OK          =    0,  // do not change BF:bad choice
    SS_NOT_AVAIL   = -100,
    SS_INIT_FAILED = -101,
    SS_POST_FAILED = -102,
    SS_FAIL        = -103,
  };

  bool ssPresent() const        { return _ssPresent; }
  bool ssEnable() const         { return _ssEnabled; }
  char * ssName()               { return _ssName; };

protected:
  void ssPresent(bool const val)  { _ssPresent = val; if (!_ssPresent) { ssEnable(false); }; };
  void ssEnable(bool const val)   { _ssEnabled = val; }


private:
  const static int _ssStrLen = 80;
  char _ssInitStr[_ssStrLen];
  // components
  char        _ssName[_ssStrLen]; 
  bool        _ssPresent;
  bool        _ssEnabled;
  DelayTimer  *_ssPollTimer;
  uint32_t    _ssPollTick_ms;
//  void name(char *);
};
