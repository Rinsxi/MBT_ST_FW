// ---------------------------------------------------------------------------
// servoHistory.cpp
//    
// Created: 9/14/2015
// ---------------------------------------------------------------------------

#include "servoHistory.h"

// ServoPID class definition or typedef should be here
class ServoPID : public PID {
public:
  // Stub methods when SERVOHISTORY is disabled
  void registerObserver(ServoHistory*) {}
  void unregisterObserver() {}
};

ServoHistory::Record ServoHistory::_history[];

ServoHistory::ServoHistory(ServoPID** servos, int numServos) 
  : _servo(servos),
    _numServos(numServos),
    _samplingFreqDivisor(1),   // sample only every nth period
    _captureStartOfMove(false),
    _idx(0),
    _counter(0),
    _size(0)
{
  this->clear();
}

void ServoHistory::start(int servoNum, bool captureStartOfMove, 
                         int samplingFreqDivisor) {
  _captureStartOfMove = captureStartOfMove;
  _samplingFreqDivisor = samplingFreqDivisor;
  // if there is a history collection already underway stop it
  this->stop();
  this->clear();
  if (servoNum < _numServos) {
    _servo[servoNum]->registerObserver(this);
  }
}

void ServoHistory::stop() {
  for (int i = 0; i < _numServos; i++) {
    _servo[i]->unregisterObserver();
  }
}

int ServoHistory::size() {
  return _size;
}

const ServoHistory::Record* ServoHistory::getRecord(int recordNum) {
  // the % operator in C/C++ is not a true modulus -- it will return a negative
  //   number if first arg is negative.  This problem can be avoided by adding
  //   _kMaxSize to the first arg to force it to a positive value.
  int i = (_kMaxSize + _idx - _size + recordNum) % _kMaxSize;
  return &_history[i];
}

void ServoHistory::newData_ISR(uint32_t time_us, int refPos, int pos, int pwm,
                               float velErr) {
  // index rollover
  if (_idx >= _kMaxSize) {
    _idx = 0;
    if (_captureStartOfMove) {
      this->stop();
      return;
    }
  }
  // record data
  if ((_counter % _samplingFreqDivisor) == 0) {
    _history[_idx].time_us = time_us;
    _history[_idx].refPos  = refPos;
    _history[_idx].pos     = pos;
    _history[_idx].pwm     = pwm;
    _idx++;
    if (_size < _kMaxSize) {
      _size++;
    }
  }
  _counter++;
}

//
// private
//

void ServoHistory::clear() {
  //memset((uint8_t*)_history, 0, _kMaxSize * sizeof(Record));
  _idx = 0;
  _counter = 0;
  _size = 0;
}

