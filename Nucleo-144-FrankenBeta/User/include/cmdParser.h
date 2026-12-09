// ---------------------------------------------------------------------------
// cmdParser.h
//    
// Description: Parses commands from the host PC.
//
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#pragma once

#include "token.h"
#include "tokenList.h"
#include "tokenPool.h"
#include "cmdQueue.h"
#include "serialPortAsync.h"


class CmdParser : public SerialPortObserver {
public:
  CmdParser(SerialPortAsync* port);
  ~CmdParser() {};

  bool commandTokensAvailable();
  TokenList commandTokens();
  // the client should call freeCommandTokens() when done with the command to
  //   free up memory
  void freeCommandTokens(TokenList commandTokens); 
  void charArrived_ISR(char c);
  void clear();

private:
  // constants
  static const char _kWordDelimiter = ' ';
  static const char _kEolDelimiter = '\r';
  
  // components
  TokenPool* _tokenPool;    // pool of reusable tokens in memory
  CmdQueue*  _cmdQueue;     // queue of available commands (in TokenList form)

  // state
  Token* _workingToken;     // chars are added to working token as they arrive
  TokenList _commandTokens; // tokens are added to list as they are completed
  bool _charactersLost;     // chars can be lost if pool runs out of tokens
  bool _needNewToken;       // at start of each word, need a new token
  bool _emptyCommand;
};

