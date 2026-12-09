// ---------------------------------------------------------------------------
// drumBypassStepper.cpp
//
// Description: Drum heater bypass motor control object created for SR1 
//
// Author: Pierre V. Baudin
// Created: 2024-02-08
// ---------------------------------------------------------------------------
//

#include "drumBypassStepper.h"

DrumBypassStepper::DrumBypassStepper(
    char * const    name,
    HeaterBypassStepperGate * gate_controller
    ) :
  _name(name),
  _gate_controller(gate_controller)
{};

DrumBypassStepper::DrumBypassStepper() {};

void
DrumBypassStepper::goToPosition( int const newTarget )
{
  
  if (_gate_controller)
  {
    _target = newTarget;
    if ( _target > 500 )
    {
      _gate_controller->execOK(HeaterBypassStepperGate::CLOSE);
      _position = ClosedPos;
    }
    else
    {
      _gate_controller->execOK(HeaterBypassStepperGate::OPEN);
      _position = OpenPos;
    }
  }
  if( _logLevel )
  {
    g_sysMon->printf( "%s set to %d\r", _name, _position );
  }
}

void
DrumBypassStepper::logLevel(int const val)
{
  _logLevel = val;
  g_sysMon->printf( "%s loglevel set to %d\r", _name, _logLevel );
}
