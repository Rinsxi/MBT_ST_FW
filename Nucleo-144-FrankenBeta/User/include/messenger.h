// ---------------------------------------------------------------------------
// messenger.h
//    
// Description: System ~ event messege manager
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 4-July-2020
// ---------------------------------------------------------------------------

#pragma once

#include <cstdarg>
#include "msgQueue.h"
#include "log.h"

class Messenger : public MsgQueue {
  public:

    Messenger(Log *);
    ~Messenger() {};

    // Log message - General log case, used for line continuation with
    // no prepending or putty log beginning of line
    // sets MsgType and prepends if not Null, else no prepending iff
    // the previous message ended with a \r, as often messages are
    // built up as separate messages
    int printf(
        MsgType,
        char const *format, 
        ...                         // optional printf parameters
        );
  
    // Info message - Helper for the simple case of Info messages
    // Alwoys prepends type (INFO)
    int printf(
        char const *format, 
        ...                         // optional printf parameters
        );

    // return number of items in the queue
    size_t queueCount( Queue const);

    // get a log message
    bool deQueue( Queue const, EventID&, size_t const msgLength, char *msgPtr );


  private:
//QD-4679513a05  ,,HtrOut ,,     Blower ,,     BeanFr ,,     Exhaust,,  AirSPF,, auxTgt,, CatSPF,,  RstSPF,, RstAut,,  VFD,,Ex,,Hopper,,Cooler,
    static size_t const   MaxPuttyLen {1024};
    Log                   *_log;

    bool                  _lastMessageEndedInReturn;

};
