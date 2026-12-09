// ---------------------------------------------------------------------------
// token.h
//    
// Description: Stores a command token and includes facilites for converting
//   the token to a numerical value (int or float).
//
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#pragma once

#include "constants.h"

class TokenList;

class Token {
public:
  Token();
  ~Token() {};

  // getter
  bool  overflowed();   // too many characters (more than allocated token size)
  bool  isInt();
  bool  isFloat();
  const char* string() const; // returns null-terminated str value of the token
  int strlen() { return _textLen; }
  int   intValue();     // returns 0 if text is not a valid integer
  float floatValue();   // returns 0 if text is not a valid float
 
  // setter
  void addChar(char c);
  void clear();

  static const int kMaxNumChars {37};


private:

  // components
  char _textStr[kMaxNumChars];

  // state
  int  _textLen;
  bool _overflow;     // too many characters (more than allocated token size)

  // other
  Token* _nextToken;  // for chaining tokens in linked list

  // private member functions
  bool convertToInt(int& intVal);        // returns T on failure
  bool convertToFloat(float& floatVal);  // returns T on failure

  // TokenList is declared a friend of Token so that it may access the 
  //   nextToken field.  We want this field to be invisible to all other clients
  //   of Token, including via getters/setters.
  friend TokenList;
};
 
