// ---------------------------------------------------------------------------
// msgQueue.h
//    
// Description: Event messege queues, header
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 4-July-2020
// ---------------------------------------------------------------------------

#pragma once

#include <cstdarg>

#include "msgTables.h"

struct SysMessage {
  MsgType   type;
  EventID   id;
  IdStatus status;
  float     data;
};

  enum class QError {
    Success = 0,
    Empty,
    Full,
    OverRun,
  };

class MsgQueue : public MsgTables {
public:

  enum Queue {
    LogOut,
    AppOut,
    // SysIn, If needed

    NumQueues,
  };

  MsgQueue();
  ~MsgQueue() {};

  //
  // queue for events, to / from policy manager
  //
  QError queue(
      Queue const,
      SysMessage const
      );
  QError queue(
      Queue const,
      MsgType const,
      EventID const,
      IdStatus const status = IdStatus::Pass,
      float const data = 0.0
      );

  // Get a SysMessage from a queue
  QError _deQueue( Queue const, SysMessage & );

  // Get a string version from the queue
  QError queueStrOut(
      Queue const,
      char *  str,
      size_t  strLen
      );

  QError status( Queue const );
private:
  static const size_t QSize  {16};

  SysMessage  _queue[NumQueues][QSize];
  size_t      _head[NumQueues], _tail[NumQueues];


};










