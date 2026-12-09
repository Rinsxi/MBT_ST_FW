// ---------------------------------------------------------------------------
// tokenList.h
//    
// Description: Stores a linked list of tokens.
//
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#pragma once

#include "token.h"

class TokenList {
public:
  TokenList();
  ~TokenList() {};

  // setters
  void add(Token* t);
  void setIncompleteFlag();
  void resetIteratorTo(int index);
  void clear();
  
  // getters
  int length();
  bool incomplete();
  Token* next();  // returns NULL if there are no more items in list
  TokenList subList(int startIndex);

private:
  // state
  Token* _first;
  Token* _last;
  Token* _next;
  int    _len;
  bool   _incomplete;  // list was too long to store in available memory
};

