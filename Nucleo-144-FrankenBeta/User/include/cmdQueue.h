// ---------------------------------------------------------------------------
// cmdQueue.h
//    
// Description: Stores commands, where each command is a list of tokens.
//
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#pragma once

#include "tokenList.h"

class CmdQueue {
public:
  CmdQueue(int size);
  ~CmdQueue() {};

  bool isFull();
  bool isEmpty();

  void enqueue(TokenList t);
  TokenList dequeue();

private:
  // constants
  const int  _kSize;

  // the commands
  TokenList* _commandTokens;  // array of commands (in TokenList form)
  
  // state
  int _head;
  int _tail;
  int _len;
};

