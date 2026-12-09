// ---------------------------------------------------------------------------
// msgQueue.cpp
//    
// Description: Event messege queues
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 27-July-2020
// ---------------------------------------------------------------------------

#include "msgQueue.h"

MsgQueue::MsgQueue()
{
  for(size_t i = 0; i < NumQueues; i++){
    _head[i] = 0;
    _tail[i] = 0;
  }
};


QError
MsgQueue::status(Queue const q){
  if( _head[q] == _tail[q] ){
    return QError::Empty;
  }
  if( (_head[q] + 1) == _tail[q] ){
    return QError::Full;
  }
  return QError::Success;
}

// queue an item. If full, overwrite the oldest entry
QError
MsgQueue::queue(
    Queue const q,
    MsgType const type,
    EventID const id,
    IdStatus const status,
    float const data
    ){
  SysMessage sysMsg;
  sysMsg.type   = type;
  sysMsg.id     = id;
  sysMsg.status = status;
  sysMsg.data   = data;
  return this->queue( q, sysMsg );
}

QError
MsgQueue::queue(
    Queue const q,
    SysMessage msg
    ){
  QError rc = QError::Success;

  size_t newHead = (_head[q] + 1) % QSize;
  if( newHead == _tail[q] ){
    rc = QError::OverRun;
  }
  _queue[q][newHead] = msg;

  _head[q] = newHead;
  
  return rc;
}
  
QError
MsgQueue::_deQueue( Queue const q, SysMessage &msg ){

  if( this->status(q) == QError::Empty ){
    return QError::Empty;
  }
  size_t newTail = (_tail[q] + 1) % QSize;

  msg = _queue[q][newTail];

  _tail[q] = newTail;
  
  return QError::Success;
}

QError
MsgQueue::queueStrOut( Queue const q, char * str, size_t strLen ){
  SysMessage msg;
  QError rc = this->_deQueue( q, msg );
  str[0] = '\0';
  if( QError::Success == rc ){
    snprintf( str, strLen, "%-5.5s %s %-5.5s %5.1f \"%s\"\r",
        this->msgTypeString( msg.type ),
        this->keyString( msg.id ),
        this->idStatusString( msg.status ),
        msg.data,
        this->verboseString ( msg.id,  msg.status ) 
        );
  }
  return rc;
}


