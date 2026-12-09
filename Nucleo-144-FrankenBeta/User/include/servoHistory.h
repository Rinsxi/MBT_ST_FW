// ---------------------------------------------------------------------------
// servoHistory.h
//    
// Description: Collects and reports servo history data.
//
// Created: 9/14/2015
// ---------------------------------------------------------------------------

#pragma once

#define SERVOHISTORY 0

#include "pid.h"

class ServoPID; // Forward declaration

#if SERVOHISTORY
class ServoHistory : public ServoObserver {
#else
class ServoHistory {
#endif
public:
  // structs
  struct Record {
    uint32_t time_us;
    int      refPos;
    int      pos;
    int      pwm;
  };

  ServoHistory(ServoPID** servos, int numServos);
  ~ServoHistory() {};

  // start / stop
  void start(int servoNum, bool captureStartOfMove, int samplingFreqDivisor);
  void stop();

  // retrieve history
  int size();
  const Record* getRecord(int recordNum);

  // called by observed servo
  void newData_ISR(uint32_t time_us, int refPos, int pos, int pwm, 
                   float velErr);

private:
  // constants
  static const int _kMaxSize = 0x8000/sizeof(Record);  // 32Kb - half of CCMRAM

  // pointers to servos
  ServoPID** _servo;                 // array of servo ptrs
  int     _numServos;

  // components
  #pragma location = 0x10008000      // 2nd half of CCMRAM
  static Record _history[_kMaxSize];

  // settings
  int  _samplingFreqDivisor;         // sample only every nth period
  bool _captureStartOfMove;

  // state
  int _idx;
  int _counter;
  int _size;                         // num records in history

  // private member functions
  void clear();
};
