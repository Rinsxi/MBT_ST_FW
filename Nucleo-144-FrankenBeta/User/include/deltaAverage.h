#include <stddef.h>
#include <cstdint>


#pragma once

class DeltaAverage {
  public:

    DeltaAverage( unsigned int const historySize, unsigned int const averageSize );
    ~DeltaAverage();

    float         dxDt( float const x );

  private:

    float         *_sampleHistory;
    unsigned int  _historySize;
    int           _head;

    unsigned int  _n_samples;
    float         _maTimesN;

    float         _newDelta(float const val);
    float         _newAverage(float const val);
};
