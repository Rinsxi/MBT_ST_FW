// ---------------------------------------------------------------------------
// cmdQueue.cpp
//    
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#pragma once

#include "cmdQueue.h"
#include "errorHandler.h"

extern ErrorHandler* g_errorHandler;


CmdQueue::CmdQueue(int size) 
  : _kSize(size),
    _head(0),
    _tail(0),
    _len(0)
{
  _commandTokens = new TokenList[_kSize];
}

bool CmdQueue::isFull() {
  return (_len == _kSize);
}

bool CmdQueue::isEmpty() {
  return (_len == 0);
}

void CmdQueue::enqueue(TokenList t) {
  if (this->isFull()) {
    g_errorHandler->registerError(ErrorHandler::CMD_QUEUE_FULL, 
                                  __FILE__, __LINE__);
  } else {
    _commandTokens[_tail] = t;
    _tail = (_tail == (_kSize-1)) ? 0 : _tail + 1;
    _len++;
  }
}

TokenList CmdQueue::dequeue() {
  TokenList t;
  // if queue is empty, return an empty token list
  if (!this->isEmpty()) {
    t = _commandTokens[_head];
    _head = (_head == (_kSize-1)) ? 0 : _head + 1;
    _len--;
  }
  return t;
}

