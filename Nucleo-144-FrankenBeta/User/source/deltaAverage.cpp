#include "deltaAverage.h"

DeltaAverage::DeltaAverage( unsigned int const historySize, unsigned int const averageSize ) :
  _sampleHistory(NULL),
  _historySize(historySize),
  _head(0),
  _n_samples(averageSize),
  _maTimesN(0.0)
{
  _sampleHistory = new float[_historySize];
  for(uint32_t i = 0; i < _historySize; i++){
    _sampleHistory[i] = 0.0;
  }
}

DeltaAverage::~DeltaAverage(){
  delete [] _sampleHistory;
  _sampleHistory = NULL;
}

float
DeltaAverage::dxDt(float const x){
  // _historySize is t(ime) in cycles
  return _newAverage( _newDelta( x )) / float(_historySize);
}
  
  
// Private functions

float
DeltaAverage::_newDelta(float const val){
  // delta is difference between new entry and oldest
  //    which gets overwritten
  float delta = val - _sampleHistory[_head];
  _sampleHistory[_head++] = val;
  _head %= _historySize;
  return delta;
}

float
DeltaAverage::_newAverage(float const val){
  _maTimesN = float(_n_samples - 1) * _maTimesN / float(_n_samples) + val;
  return _maTimesN / float(_n_samples);
}
