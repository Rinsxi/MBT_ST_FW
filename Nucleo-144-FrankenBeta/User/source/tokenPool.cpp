// ---------------------------------------------------------------------------
// tokenPool.cpp
//    
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#pragma once

#include "tokenPool.h"
#include <stdio.h>   // for NULL

//#include "mallocstats.h"

Token TokenPool::_token[];

TokenPool::TokenPool() 
  : _head(0),
    _tail(0),
    _numRemaining(_kSize)
{
}

Token* TokenPool::getToken() {
  Token* tokenPtr;
  if (_numRemaining == 0) {
    tokenPtr = NULL;
  } else {
    tokenPtr = &_token[_head];
    _head = (_head == (_kSize-1)) ? 0 : _head + 1;
    _numRemaining--;
    tokenPtr->clear();  //BF If you reuse one, you gotta' clear it!!!!
  }  
  return tokenPtr;
}

void TokenPool::freeOldestTokens(int numTokens) {
  for (int i = 0; ((i < numTokens) && (_numRemaining < _kSize)); i++) {
    _token[_tail].clear();
    _tail = (_tail == (_kSize-1)) ? 0 : _tail + 1;
    _numRemaining++;
  }
}
