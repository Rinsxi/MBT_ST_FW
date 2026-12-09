// ---------------------------------------------------------------------------
// response.cpp
//    
// Created: 9/7/2015
// ---------------------------------------------------------------------------

#include "response.h"
#include <string.h>

Response::Response() {
  this->clear();
}

void Response::setStrVal(const char* s, int len) { 
  _valType = STRING; 
  //_errorCode = Cmd::OK;
  memcpy(_strVal, s, _kMaxStrSize); // was strncpy() but need to handle binary
  _strVal[_kMaxStrSize-1] = '\0';
  _strLen = len; // 0 = null terminated, otherwise user wants a binary string
}


void Response::addStrVal(const char* s, int len) { 
  switch (_valType) {
    case NONE:
              setStrVal(s, len);
              break;
    case STRING:
              if (len > _kMaxStrSize - (_strLen + 2)) {
                len = _kMaxStrSize - (_strLen + 2);
              }
              if (len > 0) {
                _strVal[_strLen++] = ' ';
                memcpy(&(_strVal[_strLen]), s, len); // should have been strcat() but left in binary
                _strLen += len;
                _strVal[_strLen] = '\0';
              }
              break;
    case INTS:
    default:
              const char * errorStr = "SW_ERROR";
              setStrVal(errorStr, strlen(errorStr));//   flag sw error
              break;
  }
}


void Response::addIntVal(int n) {
  if (_numInts < _kMaxNumInts) {
    _valType = INTS;
    _intVal[_numInts] = n;
    _numInts++;
  }
}

void Response::clear() {
  // device should never send a newly-initialized, unpopulated response
  //   thus the initial state of 'fw internal logic error'
  _errorCode = Cmd::FW_INTERNAL_LOGIC_ERROR;
  _invalidParamNum = 0;
  _valType         = NONE;
  strcpy(_strVal, "");
  _strLen          = 0;
  _numInts         = 0;
}

/*
void Response::copyFrom(const Response& source) {
  _errorCode       = source.errorCode();
  _invalidParamNum = source.invalidParamNum();
  _valType         = source.valueType();
  memcpy(_strVal, source.stringVal(), _kMaxStrSize);
  for (int i = 0; i < _kMaxNumInts; i++) {
    _intVal[i] = source.intVal(i);
  }
  _numInts         = source.numInts();
}
*/
