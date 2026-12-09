// ---------------------------------------------------------------------------
// response.h
//    
// Description: Stores command response data.
//
// Created: 9/7/2015
// ---------------------------------------------------------------------------

#pragma once

#include "cmd.h"

class Response {
public:
  enum ValueType {
    NONE,
    STRING,
    INTS
  };
  Response();
  ~Response() {};

  // getters
  Cmd::Error errorCode() const { return _errorCode; };
  int invalidParamNum() const { return _invalidParamNum; };
  uint32_t getRxChecksum() const { return _rxChecksum; };
  ValueType valueType() const { return _valType; };
  const char* stringVal() const { return _strVal; } 
  const char* stringVal(int &len) const { len = _strLen; return _strVal; } 
  int strLen() const { return _strLen; } 
  int intVal(int idx=0) const { return idx < _numInts ? _intVal[idx] : 0; };
  int numInts() const { return _numInts; } 

  // setters
  void setErrorCode(Cmd::Error errorCode) { _errorCode = errorCode; };
  void setInvalidParamNum(int n) { _invalidParamNum = n; };
  void setRxChecksum(uint32_t n)   { _rxChecksum = n; };
  void setStrVal(const char* s, int n = 0);
  void addStrVal(const char* s, int n = 0);
  void addIntVal(int n);
  void clear();

  uint32_t crc32(const char* data, size_t length) {
      static uint32_t table[256];
      static bool initialized = false;

      if (!initialized) {
          for (uint32_t i = 0; i < 256; i++) {
              uint32_t c = i;
              for (size_t j = 0; j < 8; j++) {
                  if (c & 1) {
                      c = 0xEDB88320L ^ (c >> 1);
                  } else {
                      c = c >> 1;
                  }
              }
              table[i] = c;
          }
          initialized = true;
      }

      uint32_t crc = 0xFFFFFFFF;
      for (size_t i = 0; i < length; i++) {
          crc = table[(crc ^ static_cast<uint8_t>(data[i])) & 0xFF] ^ (crc >> 8);
      }
      return crc ^ 0xFFFFFFFF;
  }

  // make copy
  //void copyFrom(const Response& response);

private:
  // constants
  static const int _kMaxStrSize = 100;
  static const int _kMaxNumInts = 10;  // 3;

  // contents
  Cmd::Error  _errorCode;
  uint32_t    _rxChecksum;
  int         _invalidParamNum;
  ValueType   _valType;
  char        _strVal[_kMaxStrSize];
  int         _strLen;
  int         _intVal[_kMaxNumInts];
  int         _numInts;
};
