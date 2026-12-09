// ---------------------------------------------------------------------------
// messenger.cpp
//    
// Description: System health event messege manager
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 18-July-2020
// ---------------------------------------------------------------------------

#include "messenger.h"
#include <string>

Messenger::Messenger(Log * log) :
  _log(log),
  _lastMessageEndedInReturn(true) // want to start with msgType
{ };

int
Messenger::printf(
    MsgType msgType,
    char const *format, 
    ...                         // optional printf parameters
    ){
  size_t count = 0;
  char outStr[MaxPuttyLen] {""};
  
  if( (MsgType::Null != msgType) && _lastMessageEndedInReturn ){
    // At a message boundary, so need to grab from LogOut Queue, then output this message
    while( this->status( LogOut ) != QError::Empty ){
      this->queueStrOut( LogOut, outStr, sizeof(outStr) );
      _log->writeStr( outStr );
    }

    // Now put the header on the log
    count += snprintf( outStr, sizeof(outStr), "%-5.5s ", this->msgTypeString( msgType ) );
  }

  va_list args;
  va_start(args, format);
  count += vsnprintf( outStr + count, sizeof( outStr ) - count, format, args );
  va_end(args);

  _log->writeStr( outStr );

  _lastMessageEndedInReturn = ('\r' == outStr[ strlen( outStr ) - 1 ]);
  return count;
};

int
Messenger::printf( char const *format, ...){
  int count;
  char buf[MaxPuttyLen];
  va_list args;

  va_start(args, format);
  vsnprintf(buf, sizeof(buf), format, args);
  count = this->printf(MsgType::INFO, buf);

  va_end(args);
  return count;
}

