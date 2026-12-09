// ---------------------------------------------------------------------------
// bypassEvt.cpp
//
// Description: Drum bypass, EVT bang-bang version
//
// Created: 2023-04-05
// ---------------------------------------------------------------------------
//


#include "bypassEvt.h"

BypassEvt::BypassEvt(
    char * const    name,
    DigitalOutput * closeBypass
    ) :
  _name(name),
  _closeBypass(closeBypass)
{};

BypassEvt::BypassEvt() {};

void
BypassEvt::goToPosition( int const newTarget )
{
  _target = newTarget;

  // Use midway as the trip point as a first try
  bool setOpen  = _target > ((OpenPos - ClosedPos) / 2);

  if(_closeBypass){
    setOpen ? _closeBypass->off() : _closeBypass->on();
  }

  _position = setOpen ? OpenPos : ClosedPos;

  if( _logLevel )
  {
    g_sysMon->printf( "%s set to %d\r", _name, _position );
  }
}

void
BypassEvt::logLevel(int const val)
{
  _logLevel = val;
  if(_name != nullptr)
  {
    g_sysMon->printf( "%s loglevel set to %d\r", _name, _logLevel );
  }
  else
  {
    g_sysMon->printf( "BypassEvt has nullptr name\r");
  }
  
}
