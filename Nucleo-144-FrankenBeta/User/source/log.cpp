// ---------------------------------------------------------------------------
// log.cpp
//    
// Created: 8/31/2015
// ---------------------------------------------------------------------------

#include "log.h"
#include <string.h>
#include <stdio.h>    // for sprintf
#include <cstdarg>


Log::Log(SerialPortAsync* port) {
  _port = port;
}

int Log::printf(const char * format, ...) {
  char outString[_outStringLengthLimit] {'\0'};
  int count;
  va_list args;
  va_start(args, format);
  
  // Write out the formatted string.
  count = vsnprintf(outString, sizeof(outString), format, args);
  this->writeStr(outString, count);
  va_end(args);
  return count;
}

void Log::write(char* text, int len, bool blocking) {
  _port->write( text, len, blocking );
}

void Log::writeStr(char* text, bool blocking) {
  char *subStr = text;
  while( subStr = strchr( text, '\r' ) ){
    this->write( text, (subStr - text) + 1 );
    write( "\n", 1 );
    text = subStr + 1;
  }
  if( *text ){
    this->write(text, strlen(text) );
  }
}

void Log::writeInt(int i, bool blocking) {
  char string[20];
  sprintf(string, "%d", i);
  this->writeStr(string, blocking);
}

