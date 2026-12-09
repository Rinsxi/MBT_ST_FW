// ---------------------------------------------------------------------------
// inflection.h
//
// Description: inflection (peak or valley) detector, header
//
// Created: 2021-12-08 by Fox
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

class Inflection
{
  public:

    // find a peak or a valley in a temperature (or anything) over time

    // threshold is the minimum change detected, usually 0.1C
    // duration is how long the peak or valley is asserted, in seconds
    //
    // Usage:
    //  1. Instantiate and set threshold and duration
    //  2. Before scanning, invode reset()
    //  3. Every second pass a sample with update() (this does the work)
    //  4. Test for true in peak() or valley(), these only report

    Inflection( float const threshold, int const duration );
    ~Inflection(){};

    // setters
    void reset();
    void update( float const );

    // getters
    bool peak() {return _peak;};
    bool valley() {return _valley;};

  private:

    float   _threshold;
    int     _duration;

    float   _max;
    float   _min;
    float   _lastSample;

    int     _valleyTic;
    int     _peakTic;
    bool    _peak, _peakDtct;
    bool    _valley, _valleyDtct;

};
