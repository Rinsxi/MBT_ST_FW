// ---------------------------------------------------------------------------
// cmdParser.cpp
//    
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#pragma once

#include "cmdParser.h"
#include <stdio.h>   // for NULL
#include "errorHandler.h"

//#include "mallocstats.h"

extern ErrorHandler* g_errorHandler;


CmdParser::CmdParser(SerialPortAsync* port) 
  : _workingToken(NULL),
    _charactersLost(false),
    _needNewToken(true),
    _emptyCommand(true)
{
  _tokenPool = new TokenPool();
  _cmdQueue  = new CmdQueue(20);
  _commandTokens.clear();
  port->registerObserver(this);
}

bool CmdParser::commandTokensAvailable() {
  return !_cmdQueue->isEmpty();
}

TokenList CmdParser::commandTokens() {
  return _cmdQueue->dequeue();
}

void CmdParser::freeCommandTokens(TokenList commandTokens) {
  _tokenPool->freeOldestTokens(commandTokens.length());
}

void CmdParser::charArrived_ISR(char c) {
  // if characters have been lost, discard remaining chars in the line
  if (_charactersLost) {
    if (c == _kEolDelimiter) {
      // mark the command as incomplete; store it in the queue
      _commandTokens.setIncompleteFlag();
      _cmdQueue->enqueue(_commandTokens);
      // start again with next line
      _commandTokens.clear();
      _needNewToken   = true;
      _charactersLost = false;
      _emptyCommand   = true;
    }
    return;
  }

  if (_needNewToken) {
    _workingToken = _tokenPool->getToken();
    if (_workingToken == NULL) {
      // failed to get a token (no tokens left in pool)
      _charactersLost = true;
      return;
    }
    _needNewToken = false;
  }

  if ((c != _kWordDelimiter) && (c != _kEolDelimiter)) {
    // normal character
    _workingToken->addChar(c);
    _emptyCommand = false;
  } else {
    // end of word or end of line
    _workingToken->addChar('\0');  // null terminator
    _commandTokens.add(_workingToken);
    _needNewToken = true;
    if (c == _kEolDelimiter) {
      if (!_emptyCommand) {
        _cmdQueue->enqueue(_commandTokens);
      }
      _commandTokens.clear();
      _emptyCommand = true;
    }
  }
}

void CmdParser::clear(){
  _commandTokens.clear();
  _emptyCommand = true;
  _needNewToken = true;
  _charactersLost = false;
}
