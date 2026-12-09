// ---------------------------------------------------------------------------
// systemMonitor.h
//    
// Description: System Monitor & Policy
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 27-July-2020
// ---------------------------------------------------------------------------

#pragma once

#include <cstdarg>

#include "messenger.h"
#include "nvStore.h"
#include "alarmCache.h"
#include "selfTest.h"

enum class ActionEvents {
  FirstItem,
  ExpelBeans    = FirstItem,
  BypassInit,
  ShutdownDrum,
  SoftShutdownDrum,
  BeanFrontProbePreheat,
  BeanCoolerShutdown,
  CoolInDrumDuringCool,
  ResetMainBlower,
  ShutdownHeaterInterlock,
  RemoveHeaterInterlockBlock,

  NumItems,
};

enum SysMonResult {
  Pass    = 0,
  Fail    = 1,
};

class SystemMonitor : public Messenger, AlarmCache {
  public:

    SystemMonitor(Log *, NvStore *, SelfTest *);
    ~SystemMonitor() {};
    //
    // Event messages, errors, , etc. come through this
    // SystemMonitor will pass to logs according to policy
    //
    void event( 
        MsgType const,
        EventID const,
        bool const fail = false,
        float const data = 0.0
        );

    bool isEventFailDetected( EventID const id, EventSeverity const );
    bool isRoasterInCriticalFailure( EventSeverity, bool const log);
    void getAlarmConditions(uint32_t eventArray[], int const maxEventIndex, EventSeverity const severity);
    void clearAllEvents( );
    void clearEvent( EventID const id );

    // Event clearing by API which must be unconditional (in
    void clearEventUnconditional( EventID const id );
    void clearAllEventsUnconditional();

    // Actions in kiosk are initiated by the 
    bool testAndClearEvent( ActionEvents const ae ){
      bool result = _actionEvents[size_t(ae)];
      _actionEvents[size_t(ae)] = false;
      return result;
    }

    void setEvent( ActionEvents const ae ){
      if( size_t(ae) < size_t(ActionEvents::NumItems) ){
        _actionEvents[size_t(ae)] = true;
      }
    }

    bool gateEvent(const EventID event);

    const char *getFailEventMsg(EventID id) { return verboseString(id, IdStatus::Fail); };
    const char *getPassEventMsg(EventID id) { return verboseString(id, IdStatus::Pass); };
    const char *getTagEventMsg(EventID id)  { return keyString(id); };

    void setEventPassThreshold(EventID eventId, int threshold) { ccSetPassThreshold(eventId, threshold); };
    void setEventFailThreshold(EventID eventId, int threshold) { ccSetFailThreshold(eventId, threshold); };
    int  getEventPassThreshold(EventID eventId)                { return ccGetPassThreshold( eventId); };
    int  getEventFailThreshold(EventID eventId)                { return ccGetFailThreshold( eventId); };
    void resetEventCC( EventID const eventId)                  {ccResetPass( eventId ); ccResetFail( eventId ); };
    void ignorePasses( EventID const eventId)                  {_ignorePasses[int(eventId)] = true;};

  private:
    NvStore         *_nvs;
    SelfTest        *_st;

    void _alertDispatch( SysMessage const &msg );
    void _failedDispatch( SysMessage const &msg );
    void _passedDispatch( SysMessage const &msg );

    bool  _actionEvents[size_t(ActionEvents::NumItems)] {false};

};

// Define once here instead everywhere its used.
extern SystemMonitor * g_sysMon;
