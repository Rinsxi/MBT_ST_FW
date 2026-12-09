// ---------------------------------------------------------------------------
// tokenPool.h
//    
// Description: A pool of reusable tokens in memory.
//
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#pragma once

#include "token.h"

class TokenPool {
public:
  TokenPool();
  ~TokenPool() {};

  Token* getToken();  // returns NULL if pool is empty
  void   freeOldestTokens(int numTokens);

private:
  // constants
  static const int _kSize = 1804;  // 3304; // 2804;

  // contents of pool
  static Token _token[_kSize];

  // maintenance of pool
  int _head;
  int _tail;
  int _numRemaining;
};

