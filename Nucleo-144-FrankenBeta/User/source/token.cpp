// ---------------------------------------------------------------------------
// token.cpp
//    
// Created: 8/26/2015
// ---------------------------------------------------------------------------

#include "token.h"
#include <stdio.h>   // for NULL
#include <string.h>  // for strcmp
#include <stdlib.h>  // for strtol, strtof
#include "errorHandler.h"

extern ErrorHandler* g_errorHandler;


Token::Token() {
  this->clear();
}

bool Token::overflowed() {
  return _overflow;
}

bool Token::isInt() {
  int intVal;
  bool conversionFailed = this->convertToInt(intVal); 
  return !conversionFailed;
}

bool Token::isFloat() {
  float floatVal;
  bool conversionFailed = this->convertToFloat(floatVal); 
  return !conversionFailed;
}

const char* Token::string() const {
  return _textStr;
}

int Token::intValue() {
  // returns 0 if conversion fails
  int intVal;
  bool conversionFailed = this->convertToInt(intVal);
  return (conversionFailed ? 0 : intVal);  
}

float Token::floatValue() {
  // returns 0 if conversion fails
  float floatVal;
  bool conversionFailed = this->convertToFloat(floatVal); 
  return (conversionFailed ? 0 : floatVal);  
}

// it appears author of this code assumed the null comes from the caller, not
// necessarily a safe assumption
// Modified to null fill he array during clear
// If the caller tries to fill the array with non nulls, the last character
// will not be written and left as a null
void Token::addChar(char c) {
  if (_textLen >= kMaxNumChars) {
    _overflow = true;
  } else {
    if( _textLen < (kMaxNumChars - 1) )
      // Only write the character if not the last one in the array, assuring a null
    {
      _textStr[_textLen]  = c;
    }
    _textLen++;
  }
}

void Token::clear() {
  _textLen   = 0;
  memset( _textStr, '\0', kMaxNumChars );  // fill with nulls
  _overflow  = false;
  _nextToken = NULL;
}

//
// private
//

bool Token::convertToInt(int& intVal) {
  intVal = strtol(_textStr, 0, 0);
  // strtol will return a value of zero if it fails; we need to distinguish
  //   this from the case of a genuine zero val
  bool failed = ((intVal == 0) && (strcmp(_textStr, "0") != 0));
  return failed;
}

bool Token::convertToFloat(float& floatVal) {
  floatVal = strtof(_textStr, 0);
  // strtof will return a value of zero if it fails; we need to distinguish
  //   this from the case of a genuine zero val
  bool failed = ((floatVal == 0) && (strcmp(_textStr, "0") != 0) &&
                                    (strcmp(_textStr, "0.0") != 0));
  return failed;
}
