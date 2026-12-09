// ---------------------------------------------------------------------------
// inflection.cpp
//
// Description: inflection (peak or valley) detector
//
// Created: 2021-12-08
// ---------------------------------------------------------------------------

#include "inflection.h"

Inflection::Inflection(
    float const threshold,
    int const   duration
    ) :
  _threshold(threshold),
  _duration(duration)
{
  this->reset();
}

void
Inflection::reset()
{
  _max        = std::numeric_limits<int>::min();
  _min        = std::numeric_limits<int>::max();
  _lastSample = 0.0;
  _peak       = false;
  _peakDtct   = false;
  _peakTic    = 0;
  _valley     = false;
  _valleyDtct = false;
  _valleyTic  = 0;
}

void
Inflection::update( float const sample )
{
  
  float slope = sample - _lastSample;

  if(slope > _threshold)
  {
    _max      = sample;
    _peakDtct = false;

    // only want to detect valley once
    if( not _valleyDtct && sample > (_min + _threshold) ){

      _valleyTic  = _duration;
      _valley     = true;
      _valleyDtct = true;
      _peak       = false;
    }
  }

  if( slope < -_threshold){

    _min        = sample;
    _valleyDtct = false;

    // Only want to detect peak once
    if( not _peakDtct && sample < (_max - _threshold) )
    {
      _peakTic  = _duration;
      _peak     = true;
      _peakDtct = true;
      _valley   = false;
    }
  }

  _lastSample = sample;

  if( _valleyTic ){
    _valleyTic--;
    if( 0 == _valleyTic ){
      _valley = false;
    }
  }

  if( _peakTic ){
    _peakTic--;
    if( 0 == _peakTic ){
      _peak = false;
    }
  }

}

