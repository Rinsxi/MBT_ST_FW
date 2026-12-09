// ---------------------------------------------------------------------------
// log.h
//    
// Description: Handles logging of debug messages.
//
// Created: 8/26/2015
// ---------------------------------------------------------------------------

#pragma once

#include "serialPortAsync.h"

class Log {
public:
  Log(SerialPortAsync* port);
  ~Log() {};

  int printf(const char * format, ...);
  void writeStr(char* text, bool blocking=false);      // null-terminated strings only
  void writeInt(int i, bool blocking=false);

private:
  void write(char* text, int len, bool blocking=false);
  static size_t const _outStringLengthLimit {1024};
  SerialPortAsync* _port;
};

// Define once here instead everywhere its used.
// extern Log * g_log;
