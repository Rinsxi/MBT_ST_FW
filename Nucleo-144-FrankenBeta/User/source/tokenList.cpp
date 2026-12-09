// ---------------------------------------------------------------------------
// tokenList.cpp
//    
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#include "tokenList.h"
#include <stdio.h>   // for NULL

TokenList::TokenList() {
  this->clear();
}

void TokenList::add(Token* t) {
  if (_len == 0) {
    _first = t;
    _next = t;
  } else {
    _last->_nextToken = t;
  }
  _last = t;
  _last->_nextToken = NULL;
  _len++;
}

void TokenList::setIncompleteFlag() {
  _incomplete = true;
}

void TokenList::resetIteratorTo(int index) {
  _next = _first;
  for (int i = 0; (i < index) && (_next->_nextToken != NULL); i++) {
    _next = _next->_nextToken;
  }
}

void TokenList::clear() {
  _first = NULL;
  _last  = NULL;
  _next  = NULL;
  _len = 0;
  _incomplete = false;
}
  
int TokenList::length() {
  return _len;
}

bool TokenList::incomplete() {
  return _incomplete;
}

Token* TokenList::next() {
  Token* t = _next;
  if (_next != NULL) {
    _next = _next->_nextToken;
  }
  return t;
}

TokenList TokenList::subList(int startIndex) {
  // start with a copy of this list (shallow copy -- points to same tokens)
  TokenList subList = *this;
  if (startIndex >= subList._len) {
    subList.clear();
  } else {
    subList.resetIteratorTo(startIndex);
    subList._first = subList._next;
    subList._len -= startIndex;
  }
  return subList;
}

