// ---------------------------------------------------------------------------
// FifoParser.cpp
//    
// Created: 11/9/2016
// ---------------------------------------------------------------------------

#pragma once

#include "fifoParser.h"


FifoParser::FifoParser(SerialPortAsync* port) 
{
  port->registerObserver(this);
  _queue = new Token();
}

void FifoParser::charArrived_ISR(char c) {
  // normal character
  _queue->addChar(c);
}
