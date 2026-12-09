// ---------------------------------------------------------------------------
// subsystem.cpp
//    
// Created: 12/11/2019  Copenhagen
// Extension of 'comms' group of elements - standardizing API presented  
// ---------------------------------------------------------------------------
#include <stdio.h>
#include <string.h>
#include "log.h"

#include "subsystem.h"

Subsystem::Subsystem( char * const name)
  : 
  _ssPresent(false),
  _ssEnabled(false),
  _ssPollTimer(nullptr),
  _ssPollTick_ms(0)
{
  strncpy(_ssName, name, _ssStrLen);
  strncpy(_ssInitStr, "", _ssStrLen);
}

// eof
