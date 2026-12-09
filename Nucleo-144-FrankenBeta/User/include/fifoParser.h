// ---------------------------------------------------------------------------
// fifoParser.h
//    
// Description: Parses (binary) commands from the host PC.
//
// Created: 11/9/2016
// ---------------------------------------------------------------------------

#pragma once

#include "token.h"
#include "serialPortAsync.h"


class FifoParser : public SerialPortObserver {
public:
  FifoParser(SerialPortAsync* port);
  ~FifoParser() {};

  void charArrived_ISR(char c);
  const char* string() const { return _queue->string(); }
  int strlen() { return _queue->strlen(); }
  void clear() { _queue->clear(); }

private:
  // constants

  // components
  Token * _queue;

  // state
};
