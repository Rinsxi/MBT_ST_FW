
// ---------------------------------------------------------------------------
// msgTables.cpp
//    
// Description: System health event messege tables
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 22-July-2020
// ---------------------------------------------------------------------------

#include "msgTables.h"
#include "config.h"
#include "kiosk.h"


inline EventSeverity operator|( EventSeverity const a, EventSeverity const b )
{
  return EventSeverity( int(a) | int(b) );
}


char const *
MsgTables::msgTypeString( MsgType const type){
  char const * str = _typeTable[ size_t(size_t(type) < size_t(MsgType::NumItems) ? type : MsgType::Invalid) ];
  if (str == nullptr){
    str = _typeTable[size_t(MsgType::Invalid)];
  };
  return str;
};

char const *
MsgTables::keyString( EventID const id ){
  char * str = _eventTable[ size_t(size_t(id) < size_t(EventID::NumItems) ? id : EventID::Invalid) ].key;
  if (str == nullptr){
    str = _eventTable[size_t(EventID::Invalid)].key;
  };
  return str;
};

char const *
MsgTables::verboseString( EventID const id, IdStatus const status){
  char const * str = 
    _eventTable[ size_t(size_t(id) < size_t(EventID::NumItems) ? id : EventID::Invalid) ].verbose[size_t(status)];
  if (str == nullptr){
    str = _eventTable[size_t(EventID::Invalid)].verbose[size_t(status)];
  };  
  return str;
};


char const *
MsgTables::idStatusString( IdStatus const status ){
  char * str = (char *)_idStatusStr[ size_t(size_t(status) < size_t(IdStatus::NumItems) ? status : IdStatus::Invalid) ];
  return str;
};

bool
MsgTables::ccIncrementAndTest( EventID const id, bool const fail, bool const nvsFail){
  if( EventID::NumItems <= id ){
    return false;
  }

  ChangeCounter ccindex = _eventTable[size_t(id)].ccIdx;
  size_t index = size_t(ccindex);

  if( size_t(ChangeCounter::Null) == index ){
    // If no change counter, must let the caller decide
    return false;
  }


  // Reset changeCounter of the opposite event
  // i.e., if we're failing, we no longer have concurrent passes to count
  fail ? ccResetPass(id) : ccResetFail(id);

  // Increment respective count if the limit hasnt been reached
  if( fail && _changeCounterData[index].failCount < _changeCounterData[index].failThreshold){
    _changeCounterData[index].failCount++;
  }
  if( not fail && _changeCounterData[index].passCount < _changeCounterData[index].passThreshold){
    _changeCounterData[index].passCount++;
  }

  // return fail (true) if we have an active alarm and not yet passing, or just reached fail threshold,
  // otherwise return pass (false)
  return (nvsFail && _changeCounterData[index].passCount < _changeCounterData[index].passThreshold)
      || (_changeCounterData[index].failCount == _changeCounterData[index].failThreshold);
  
}

void
MsgTables::ccResetFail( EventID const id){
  if( EventID::NumItems <= id )
  {
    return;
  }
  ChangeCounter ccindex = _eventTable[size_t(id)].ccIdx;
  if( ccindex != ChangeCounter::Null )
  {
    _changeCounterData[size_t(ccindex)].failCount = 0;
  }
}

void
MsgTables::ccResetPass( EventID const id){
  if( EventID::NumItems <= id )
  {
    return;
  }
  ChangeCounter ccindex = _eventTable[size_t(id)].ccIdx;
  if( ccindex != ChangeCounter::Null )
  {
    _changeCounterData[size_t(ccindex)].passCount = 0;
  }
}

bool
MsgTables::ccExists( EventID const id ){
  if( EventID::NumItems <= id ){
    return false;
  }
  ChangeCounter ccindex = _eventTable[size_t(id)].ccIdx;
  return ChangeCounter::Null != ccindex;
}


//--------------------------------------------
bool MsgTables::isEventCritical(EventID eventId, EventSeverity severity)
{
  if( eventId >= EventID::NumItems ){
    return false;
  }


  return 0 != ( int(_eventTable[int(eventId)].severity) & int(severity) );
}

//--------------------------------------------
bool MsgTables::isEventUnused(EventID eventId)
{
  if( eventId >= EventID::NumItems ){
    return false;
  }

  return  EventSeverity::Unused == _eventTable[int(eventId)].severity;
}

//--------------------------------------------
void MsgTables::ccSetPassThreshold(EventID eventId, int threshold)
{
  if( eventId >= EventID::NumItems ){
    return;
  }

  ChangeCounter ccindex = _eventTable[int(eventId)].ccIdx;
  if( ccindex != ChangeCounter::Null )
  {
    _changeCounterData[size_t(ccindex)].passThreshold = threshold;
  }
}

//--------------------------------------------
void MsgTables::ccSetFailThreshold(EventID eventId, int threshold)
{
  if( eventId >= EventID::NumItems ){
    return;
  }

  ChangeCounter ccindex = _eventTable[int(eventId)].ccIdx;
  if( ccindex != ChangeCounter::Null )
  {
    _changeCounterData[size_t(ccindex)].failThreshold = threshold;
  }
}

//--------------------------------------------
int MsgTables::ccGetPassThreshold(EventID eventId)
{
  if( eventId >= EventID::NumItems ){
    return -1;
  }

  ChangeCounter ccindex = _eventTable[int(eventId)].ccIdx;
  if( ccindex != ChangeCounter::Null )
  {
    return _changeCounterData[size_t(ccindex)].passThreshold;
  }
  else
  {
    return -1;
  }
}

//--------------------------------------------
int MsgTables::ccGetFailThreshold(EventID eventId)
{
  if( eventId >= EventID::NumItems ){
    return -1;
  }

  ChangeCounter ccindex = _eventTable[int(eventId)].ccIdx;
  if( ccindex != ChangeCounter::Null )
  {
    return _changeCounterData[size_t(ccindex)].failThreshold;
  }
  else
  {
    return -1;
  }
}

int MsgTables::getEventSeverity(EventID eventId){
  if( eventId >= EventID::NumItems ){
    return 0; 
  }
  return int(_eventTable[int(eventId)].severity);
}

uint32_t MsgTables::getEventMask(EventID eventId)
{
  if( eventId >= EventID::NumItems ){
      return 0; 
  }
  return _eventTable[int(eventId)].stateGateMask;
}

//--------------------------------------------
const char * MsgTables::getEventLevel(EventID eventId)
{
  if( eventId >= EventID::NumItems ){
    return "oob";
  }

  switch( EventSeverity( int(_eventTable[int(eventId)].severity) & int(EventSeverity::LevelMask) )){
    case EventSeverity::Level10:
      return "10";
      break;
    case EventSeverity::Level20:
      return "20";
      break;
    case EventSeverity::Level30:
      return "30";
      break;
    case EventSeverity::Level40:
      return "40";
      break;
    case EventSeverity::Level50:
      return "50";
      break;
    default:
      return "nf";
      break;
  }
}


MsgTables::TypeSettings MsgTables::_typeSettings[] = {
  /*  MsgType::Null      */ { false  },
  /*  MsgType::LOG       */ { true  },
  /*  MsgType::INFO      */ { true  },
  /*  MsgType::AST       */ { false }, // must disable AST at boot 
  /*  MsgType::POST      */ { true  },
  /*  MsgType::POST1     */ { true  },
  /*  MsgType::POST2     */ { true  },
  /*  MsgType::POST3     */ { true  },
  /*  MsgType::BIST      */ { true  },
  /*  MsgType::MAINT     */ { true  },
  /*  MsgType::TEST      */ { true  },
  /*  MsgType::Invalid   */ { false  }
};

//!TODO: this could just be a switch case 
char const * const MsgTables::_typeTable[] = {
  /*  [MsgType::Null]    */   "NULL",
  /*  [MsgType::LOG]     */   "LOG",
  /*  [MsgType::INFO]    */   "INFO",
  /*  [MsgType::AST]     */   "AST",
  /*  [MsgType::POST]    */   "POST",
  /*  [MsgType::POST1]   */   "POST1",
  /*  [MsgType::POST2]   */   "POST2",
  /*  [MsgType::POST3]   */   "POST3",
  /*  [MsgType::BIST]    */   "BIST",
  /*  [MsgType::MAINT]   */   "MAINT",
  /*  [MsgType::TEST]    */   "TEST",
  /*  [MsgType::Invalid] */   "Invld",
};

char const * const MsgTables::_idStatusStr[] {
  /* [IdStatus::Pass]    */ "Pass",
  /* [IdStatus::Alert]   */ "Alert",
  /* [IdStatus::Fail]    */ "FAIL",
  /* [IdStatus::Invalid] */ "INVLD",
};
    
const MsgTables::EventConsts MsgTables::_eventTable[] = {
  /*  [EventID::Log]                       */ { "LOG",                              { "Log",                         "Log",                            "Log",                              "Log"           }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::InletTC]                   */ { "Inlet_TC",                         { "Inlet_TC0_OK",                "Inlet_TC0_Failing",              "Inlet_TC0_Fail",                   ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatRoastBlocked) | int(EventSeverity::Level50) )                                          ,  ChangeCounter::TC4                            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanFrTC]                  */ { "Bean_Fr_TC",                       { "BeanFr_TC1_OK",               "BeanFr_TC1_Failing",             "BeanFr_TC1_Fail",                  ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatRoastBlocked) | int(EventSeverity::Level50) )                                          ,  ChangeCounter::TC1                            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BypassTC]                  */ { "BypassExit_TC",                    { "ByPassExit_TC2_OK",           "ByPassExit_TC2_Failing",         "ByPassExit_TC2_Fail",              ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatRoastBlocked) | int(EventSeverity::Level50) )                                          ,  ChangeCounter::TC2                            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::HtrOutTC]                  */ { "Htr_Out_TC",                       { "HtrOut_TC3_OK",               "HtrOut_TC3_Failing",             "HtrOut_TC3_Fail",                  ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatRoastBlocked) | int(EventSeverity::Level50) )                                          ,  ChangeCounter::TC3                            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BlowerTC]                  */ { "LOG",                              { "Log",                         "Log",                            "Log",                              "Log"           }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::CatTC]                     */ { "LOG",                              { "Log",                         "Log",                            "Log",                              "Log"           }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::DrumBtmTC]                 */ { "Drum_Btm_TC",                      { "DrumBtm_TC6_OK",              "DrumBtm_TC6_Failing",            "DrumBtm_TC6_Fail",                 ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatRoastBlocked) | int(EventSeverity::Level50) )                                          ,  ChangeCounter::TC6                            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::TC7op]                     */ { "TC7_op",                           { "Unused_TC7_OK",               "Unused_TC7_Failing",             "Unused_TC7_Fail",                  ""              }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::TC7                            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::TC8op]                     */ { "TC8_op",                           { "Unused_TC8_OK",               "Unused_TC8_Failing",             "Unused_TC8_Fail",                  ""              }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::TC8                            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::TC9op]                     */ { "TC9_op",                           { "Unused_TC9_OK",               "Unused_TC9_Failing",             "Unused_TC9_Fail",                  ""              }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::TC9                            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::TC10op]                    */ { "TC10_op",                          { "Unused_TC10_OK",              "Unused_TC10_Failing",            "Unused_TC10_Fail",                 ""              }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::TC10                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BnCoolrTC]                 */ { "Bn_Coolr_TC",                      { "BnCoolr_TC11_OK",             "BnCoolr_TC11_Failing",           "BnCoolr_TC11_Fail",                ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatRoastBlocked) | int(EventSeverity::Level50) )                                          ,  ChangeCounter::TC11                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::Bucket]                    */ { "Bucket_Not_Present",               { "Bucket_Presence_OK",          "Bucket_Not_Present",             "Bucket_Not_Present",               ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::NonBlocking)        | int(EventSeverity::Level30) )                                           ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BucketFull]                */ { "Bucket_Full",                      { "Bucket_OK",                   "Bucket_Full",                    "Bucket_Full",                      ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::NonBlocking)        | int(EventSeverity::Level50) )                                           ,  ChangeCounter::BucketFull                     , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::watlowTC_A]                */ { "TC_watlow_Air",                    { "Watlow_TC_Air_OK",            "Watlow_TC_Air_Failing",          "Watlow_TC_Air_Fail",               ""              }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::WatlowTC_A                     , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::watlowTC_B]                */ { "TC_watlow_Aux",                    { "Watlow_TC_Aux_OK",            "Watlow_TC_Aux_Failing",          "Watlow_TC_Aux_Fail",               ""              }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::WatlowTC_B                     , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::watlowSafe_A]              */ { "Safe_watlow_Air",                  { "Watlow_TC_Air_OK",            "Watlow_TC_Air_Failing",          "Watlow_TC_Air_Fail",               ""              }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::WatlowSafe_A                   , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::watlowSafe_B]              */ { "Safe_watlow_Aux",                  { "Watlow_TC_Aux_OK",            "Watlow_TC_Aux_Failing",          "Watlow_TC_Aux_Fail",               ""              }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::WatlowSafe_B                   , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BoardRev]                  */ { "Board_Rev",                        { "Board_Rev_OK",                "Wrong_Board_Rev",                "Wrong_Board_Rev",                  ""              }, EventSeverity( int(EventSeverity::NonBlocking)    | int(EventSeverity::Level20) )                                                                                                                             ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::DigitalOutput]             */ { "Digital_Output",                   { "DigitalOutpus_OK",            "Wrong_DigitalOutpus_Pins",       "Wrong_DigitalOutpus_Pins",         ""              }, EventSeverity( int(EventSeverity::NonBlocking)    | int(EventSeverity::Level20) )                                                                                                                             ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::ModBusComm]                */ { "ModBus_Comm",                      { "ModBus_Comm_OK",              "Error_on_ModBus_Comm",           "Error_on_ModBus_Comm.",            ""              }, EventSeverity( int(EventSeverity::NonBlocking)    | int(EventSeverity::Level20) )                                                                                                                             ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanLoad]                  */ { "Bean_Load",                        { "BeanLoad_OK",                 "BeanLoad_Failing",               "BeanLoad_Fail",                    ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatRoastBlocked)| int(EventSeverity::Level40) )                                                                                    ,  ChangeCounter::BeanLoad                       , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::TrayFull]                  */ { "Tray_Full",                        { "TrayContent_OK",              "Tray_Full",                      "Tray_Full",                        ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastBlocked)       | int(EventSeverity::Level30) )                                                                                    ,  ChangeCounter::TrayFull                       , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanExit]                  */ { "Bean_Exit",                        { "BeanExit_OK",                 "BeanExit_Failing",               "BeanExit_Fail",                    ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatRoastBlocked)| int(EventSeverity::Level40) )                                           ,  ChangeCounter::BeanExit                       , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::DrumAgNonCrit]             */ { "Drum_Ag_Non_Crit",                 { "DrumAgNonCrit_OK",            "DrumAgitatorVFD_Failing",        "DrumAgitatorVFD_0.8A",             ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatRoastBlocked)     | int(EventSeverity::Level50))                                                                                ,  ChangeCounter::DrumAgNonCrit                  , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::MainBlowerCrit]            */ { "MainBlower_Critical",              { "MainBlowerCrit_OK",           "MainBlowerCrit_Failing",         "MainBlowerCrit_Fail",              ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level50))                                                                                     ,  ChangeCounter::MainBlowerCrit                 , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::Bypass]                    */ { "Bypass_Level_3",                   { "Bypass_OK",                   "Bypass_Failing",                 "Bypass_Fail",                      ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level50))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanCooling]               */ { "Bean_Cooling",                     { "BeanCooling_OK",              "BeanCooling_Failing",            "BeanCooling_Fail",                 ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::NonBlocking)        | int(EventSeverity::Level20))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BypassLevel2]              */ { "Bypass_Level_2",                   { "Bypass_OK",                   "Bypass_Failing",                 "Bypass_Fail",                      ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level50))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::ExhaustBlowerCrit]         */ { "ExhaustBlower_Critical",           { "ExhaustBlowerCrit_OK",        "ExhaustBlowerCrit_Failing",      "ExhaustBlowerCrit_Fail",           ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked) )                                                                                                                      ,  ChangeCounter::ExhaustBlowerCrit              , Kiosk::DEFAULT_STATE_GATE_MASK & unmask( Kiosk::ST_PREHEAT_MASK | Kiosk::ST_ROAST_MASK )  },
  /*  [EventID::DoNotUse0]                 */ { "LOG",                              { "Log",                         "Log",                            "Log",                              "Log"           }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::CoolBeansInDrum]           */ { "Cool_Beans_In_Drum",               { "CoolBeansInDrum_OK",          "Cooling_Beans_In_Drum",          "Cooling_Beans_In_Drum",            ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::NonBlocking)        | int(EventSeverity::Level20))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanFrontProbeProfile]     */ { "Bean_Fr_Profile",                  { "BeanFrProfile_OK",            "Bean_Front_Profile_Failing",     "Bean_Front_Profile_Fail",          ""              }, Config::pyra() ? EventSeverity::Unused :EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::NonBlocking)        | int(EventSeverity::Level30))                                             ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::InterlockBlower]           */ { "Interlock_Blwr",                   { "InterlockBlower_OK",          "InterlockBlower_Fail",           "InterlockBlowerFail",              ""              }, EventSeverity( int(EventSeverity::NonBlocking)    | int(EventSeverity::Level20) )                                                                                                                             ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::InterlockMainHeater]       */ { "Interlock_Mn_Htr",                 { "InterlockMainHtr_OK",         "InterlockMainHtr_Open",          "InterlockMainHtrOpen",             ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatBlocked)      | int(EventSeverity::Level50))  ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::InterlockAuxHeater]        */ { "Interlock_Aux_Htr",                { "InterlockAuxHtr_OK",          "InterlockAuxHtr_Open",           "InterlockAuxHtrOpen",              ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatBlocked)      | int(EventSeverity::Level50))  ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::InterlockDrum]             */ { "Interlock_Drum",                   { "InterlockDrum_OK",            "InterlockDrum_Open",             "InterlockDrumOpen",                ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatBlocked)      | int(EventSeverity::Level50))  ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BypassStuck]               */ { "BypassStuck",                      { "BypassStuck_OK",              "Bypass_Stuck",                   "Bypass_Stuck",                     ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::NonBlocking)        | int(EventSeverity::Level20))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::DrumAgCritical]            */ { "Drum_Ag_Crit",                     { "DrumAgitatorCrit_OK",         "DrumAgitatorStopped",            "DrumAgitatorStopped",              ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatRoastBlocked) | int(EventSeverity::Level50))                                           ,  ChangeCounter::DrumAgCritical                 , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanFrontProbePreheat]     */ { "Bean_Front_Preheat",               { "BeanFrPreheat_OK",            "BeanFr_Preheat_Failing",         "BeanFr_Preheat_Fail",              ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::CriticalPersistent) | int(EventSeverity::PreheatBlocked)      | int(EventSeverity::Level50))  ,  ChangeCounter::BeanFrontProbePreheat          , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::RoastCurve]                */ { "Roast_Curve",                      { "RoastCurve_OK",               "RoastCurve_Incomplete",          "NoRoastCurve",                     ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastBlocked)       | int(EventSeverity::Level40))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::Hopper]                    */ { "Hopper",                           { "Hopper_OK",                   "Hopper_Not_Present",             "Hopper_Not_Present",               ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::RoastBlocked)   | int(EventSeverity::Level30))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanConfirmation]          */ { "Bean_Confirm",                     { "BeanConfirmation_OK",         "Beans_Not_Confirmed",            "Beans_Not_Confirmed",              ""              }, EventSeverity( int(EventSeverity::RoastBlocked)   | int(EventSeverity::Level30))                                                                                                                              ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::TrayNotPresent]            */ { "Tray_Not_Present",                 { "TrayPresence_OK",             "Tray_Not_Present",               "Tray_Not_Present",                 ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastCoolBlocked)   | int(EventSeverity::Level30))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::UnlimitedPreheat]          */ { "Unlimited_Preheat",                { "UnlimitedPreheat_OK",         "Unlimited_Preheat_Enabled",      "Unlimited_Preheat_Enabled",        ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastBlocked)       | int(EventSeverity::Level40))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::PreheatTimeout]            */ { "Preheat_Timeout",                  { "Preheat_Timeout_OK",          "Preheat_Timing_Out",             "Preheat_Timed_Out",                ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastBlocked)     | int(EventSeverity::Level30))                                                                                       ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::PreheatOverheat]           */ { "Preheat_Overheat",                 { "Preheat_Temp_OK",             "Preheat_Overheating",            "Preheat_Overheated",               ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level50))                                                                                     ,  ChangeCounter::PreheatOverheat                , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::DrumEmpty]                 */ { "Drum_Empty",                       { "Drum_Empty_OK",               "Drum_Empty",                     "Drum_Empty",                       ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level30))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::ChaffCan]                  */ { "Chaff_Can",                        { "Chaff_Can_OK",                "Chaff_Can_Not_Sealed",           "Chaff_Can_Not_Sealed",             ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level30))                                            ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::WaterBottle]               */ { "Water_Bottle",                     { "Water_Bottle_OK",             "Water_Bottle_Not_Present",       "Water_Bottle_Not_Present",         ""              }, Config::pyra() ? EventSeverity::Unused : EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level30))                                            ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::CoolerEmpty]               */ { "Cooler_Empty",                     { "Cooler_Empty_OK",             "Cooler_Empty",                   "Cooler_Empty",                     ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level50))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanDropOpen]              */ { "Bean_Drop_Open",                   { "BeanDrop_OK",                 "BeanDrop_Failing_To_Close",      "BeanDrop_Stuck_Open",              ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatRoastBlocked)| int(EventSeverity::Level50))                                                                                     ,  ChangeCounter::BeanDropOpen                   , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanDropClosed]            */ { "Bean_Drop_Closed",                 { "BeanDrop_OK",                 "BeanDrop_Failing_To_Open",       "BeanDrop_Stuck_Closed",            ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatRoastBlocked)| int(EventSeverity::Level50))                                                                                     ,  ChangeCounter::BeanDropClosed                 , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BluCoolingTraySensorFault] */ { "BluTray_SensorError",              { "BluTraySensor_OK",            "BluTrayOpto_NotTriggering",      "BluTrayPositionUnkown",            ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastCoolBlocked)   | int(EventSeverity::Level30) )                                                                                    ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BldcInitializationError]   */ { "BldcInit_Error",                   { "BldcInit_OK",                 "Bldc_Settings_Check_Failed",     "Bldc_Init_Fail",                   ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatRoastBlocked)| int(EventSeverity::Level30)  )                                                                                   ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BluLoadFailure]            */ { "BluLoadFailure",                   { "BluLoad_OK",                  "BluLoadFailure",                 "BluLoadFailure",                   ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::NonBlocking)        | int(EventSeverity::Level20) )                                                                                    ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::ExhaustBlowerRuntime]      */ { "Exhaust_Blower_RuntimeFail",       { "ExhaustBlowerRuntime_OK",     "ExhaustBlower_Failing",          "ExhaustBlowerRuntime_Fail",        ""              }, EventSeverity(int(EventSeverity::NonBlocking) | int(EventSeverity::Level10))                                                                                                                                  ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::MainBlowerRuntime]         */ { "Main_Blower_RuntimeFail",          { "MainBlowerRuntime_OK",        "MainBlowerRuntime_Failing",      "MainBlowerRuntime_Fail",           ""              }, EventSeverity(int(EventSeverity::NonBlocking) | int(EventSeverity::Level10))                                                                                                                                  ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::DrumAgMotorStall]          */ { "Drum_Ag_Motor_Stall",              { "DrumAgStall_OK",              "DrumAgitator_Stalled",           "DrumAgitatorStall",                ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatRoastBlocked)| int(EventSeverity::Level30))                                                                                     ,  ChangeCounter::DrumAgMotorStall               , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanCoolingTimeout]        */ { "Bean_Cooling_Timeout",             { "BeanCoolTimeout_OK",          "BeanCooling_TimeExceeded",       "BeanCoolingTimeout",               ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatRoastBlocked)| int(EventSeverity::Level50))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanCoolingRiseTimeout]    */ { "Bean_Cool_Temp_Rise_Timeout",      { "CoolingRiseTimeout_OK",       "CoolingTempRise_TimeExceeded",  "CoolingRiseTimeout",               ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::NonBlocking)| int(EventSeverity::Level10))                                                                                             ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BluCoolingTrayMotorFault]  */ { "BluTray_MotorError",               { "BluTrayMotor_OK",             "BluTrayMotor_Fault",             "BluTrayMotor_Fault",               ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastCoolBlocked)   | int(EventSeverity::Level30) )                                                                                    ,  ChangeCounter::BluCoolingTrayMotorFault       , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanLoadMotorFault]        */ { "BeanLoad_MotorError",              { "BeanLoadMotor_OK",            "BeanLoadMotor_Fault",            "BeanLoadMotor_Fault",              ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastCoolBlocked)   | int(EventSeverity::Level30) )                                                                                    ,  ChangeCounter::BeanLoadMotorFault             , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanSlideMotorFault]       */ { "BeanSlide_MotorError",             { "BeanSlideMotor_OK",           "BeanSlideMotor_Fault",           "BeanSlideMotor_Fault",             ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastCoolBlocked)   | int(EventSeverity::Level30) )                                                                                    ,  ChangeCounter::BeanSlideMotorFault            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::HeaterBypassMotorFault]    */ { "HeaterBypass_MotorError",          { "HeaterBypassMotor_OK",        "HeaterBypassMotor_Fault",        "HeaterBypassMotor_Fault",          ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastCoolBlocked)   | int(EventSeverity::Level30) )                                                                                    ,  ChangeCounter::HeaterBypassMotorFault         , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BluCoolingTrayNotMoving]   */ { "BluTray_Stuck",                    { "BluTrayStuck_OK",             "BluTrayMotor_NotMoving",         "BluTrayMotor_NotMoving",           ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::RoastCoolBlocked)   | int(EventSeverity::Level30) )                                                                                    ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::ExhaustBlowerOneRuntime]   */ { "Exhaust_BlowerOne_RuntimeFail",    { "ExhaustBlowerOneRuntime_OK",  "ExhaustBlowerOne_Failing",       "ExhaustBlowerOneRuntime_Fail",     ""              }, EventSeverity(int(EventSeverity::NonBlocking) | int(EventSeverity::Level10))                                                                                                                                  ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK & unmask( Kiosk::ST_PREHEAT_MASK | Kiosk::ST_ROAST_MASK )  },
  /*  [EventID::ExhaustBlowerTwoRuntime]   */ { "Exhaust_BlowerTwo_RuntimeFail",    { "ExhaustBlowerTwoRuntime_OK",  "ExhaustBlowerTwo_Failing",       "ExhaustBlowerTwoRuntime_Fail",     ""              }, EventSeverity(int(EventSeverity::NonBlocking) | int(EventSeverity::Level10))                                                                                                                                  ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK & unmask( Kiosk::ST_PREHEAT_MASK | Kiosk::ST_ROAST_MASK )  },
  /*  [EventID::BeanCoolingWarning1]       */ { "Bean_Cooling_Warning1",            { "BeanCoolWarning1_OK",         "BeanCooling_TimeExceeded",       "BeanCoolingWarning1",              ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::Level20))                                                                                                                              ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::BeanCoolingWarning2]       */ { "Bean_Cooling_Warning2",            { "BeanCoolWarning2_OK",         "BeanCooling_TimeExceeded",       "BeanCoolingWarning2",              ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::Level20))                                                                                                                              ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::RoastFailedToReachTarget]  */ { "RoastFailedToReachTarget",         { "Roast_OK",                    "Roast_Failed",                   "Roast_Failed",                     ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level30))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::MainBlowerEffortWarning]   */ { "MainBlowerEffort_Warning",         { "MainBlowerEffort_OK",         "MainBlowerEffort_Warning",       "MainBlowerEffort_Warning",         ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::Level20))                                                                                                                              ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::PreheatTimeoutMax]         */ { "Preheat_Timeout_Max",              { "Preheat_Timeout_Max_OK",      "Preheat_Timing_Out_Max",         "Preheat_Timed_Out_Max",            ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked)     | int(EventSeverity::Level30))                                                                                     ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*. [EventID::HeaterStuckClosedCrit]     */ { "Heater_Stuck_Closed_Crit",         { "HeaterStuckClosed_OK",        "Heater_Stuck_Closed_Crit",      "Heater_Stuck_Closed_Crit",          ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked) | int(EventSeverity::RoastBlocked) | int(EventSeverity::Level50))                                                      ,  ChangeCounter::HeaterStuckClosedCrit          , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*. [EventID::HeaterStuckOpenCrit]       */ { "Heater_Stuck_Open_Crit",           { "HeaterStuckOpen_OK",          "Heater_Stuck_Open_Crit",        "Heater_Stuck_Open_Crit",            ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked) | int(EventSeverity::RoastBlocked) | int(EventSeverity::Level50))                                                      ,  ChangeCounter::HeaterStuckOpenCrit            , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*. [EventID::HeaterShortedCrit]         */ { "Heater_Shorted_Crit",              { "HeaterShorted_OK",            "Heater_Shorted_Crit",           "Heater_Shorted_Crit",               ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatBlocked) | int(EventSeverity::RoastBlocked) | int(EventSeverity::Level50))                                                      ,  ChangeCounter::HeaterShortedCrit              , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*. [EventID::HeaterDegradedWarn]        */ { "Heater_Degraded_Warn",             { "HeaterDegraded_OK",           "Heater_Degraded_Warn",          "Heater_Degraded_Warn",              ""              }, EventSeverity( int(EventSeverity::NonBlocking) | int(EventSeverity::Level20))                                                                                                                                 ,  ChangeCounter::HeaterDegradedWarn             , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*. [EventID::HeaterUnexpectedStateWarn] */ { "Heater_Unexpected_State_Warn",     { "HeaterUnexpectedState_OK",    "Heater_Unexpected_State_Warn",  "Heater_Unexpected_State_Warn",      ""              }, EventSeverity( int(EventSeverity::NonBlocking) | int(EventSeverity::Level20))                                                                                                                                 ,  ChangeCounter::HeaterUnexpectedStateWarn      , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*. [EventID::HeaterInterlockTrippedWarn]*/ { "Heater_Interlock_Tripped_Warn",    { "HeaterInterlockTripped_OK",   "Heater_Interlock_Tripped",     "Heater_Interlock_Tripped",           ""              }, EventSeverity( int(EventSeverity::NonBlocking) | int(EventSeverity::Level20))                                                                                                                                 ,  ChangeCounter::HeaterInterlockTrippedWarn     , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::CoolingInDrumCompleted]    */ { "CoolingInDrum_Completed",          { "CoolingInDrumCompleted_OK",   "CoolingInDrumCompleted",         "CoolingInDrumCompleted",           ""              }, EventSeverity( int(EventSeverity::CriticalNotify) | int(EventSeverity::PreheatRoastBlocked) | int(EventSeverity::Level20))                                                                                    ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
  /*  [EventID::Invalid]                   */ { "Invalid0",                         { "Invalid1",                    "Invalid2",                       "Invalid3",                       "Invalid4",       }, EventSeverity::Unused                                                                                                                                                                                         ,  ChangeCounter::Null                           , Kiosk::DEFAULT_STATE_GATE_MASK                                                            },
};



MsgTables::ChangeCounterData MsgTables::_changeCounterData[] {
  /* [ChangeCounter::Null]                      */ { 0, 0 },
  /* [ChangeCounter::TC0]                       */ { 1, 5 },
  /* [ChangeCounter::TC1]                       */ { 1, 5 },
  /* [ChangeCounter::TC2]                       */ { 1, 5 },
  /* [ChangeCounter::TC3]                       */ { 1, 5 },
  /* [ChangeCounter::TC4]                       */ { 1, 5 },
  /* [ChangeCounter::TC5]                       */ { 1, 5 },
  /* [ChangeCounter::TC6]                       */ { 1, 5 },
  /* [ChangeCounter::TC7]                       */ { 1, 5 },
  /* [ChangeCounter::TC8]                       */ { 1, 5 },
  /* [ChangeCounter::TC9]                       */ { 1, 5 },
  /* [ChangeCounter::TC10]                      */ { 1, 5 },
  /* [ChangeCounter::TC11]                      */ { 1, 5 },
  /* [ChangeCounter::BucketFull]                */ { 3, 1 },
  /* [ChangeCounter::BeanLoad]                  */ { 1, 2 },
  /* [ChangeCounter::BeanDropOpen]              */ { 1, 2 },
  /* [ChangeCounter::BeanDropClosed]            */ { 1, 2 },
  /* [ChangeCounter::BeanExit]                  */ { 1, 2 },
  /* [ChangeCounter::WatlowTC_A]                */ { 1, 5 },
  /* [ChangeCounter::WatlowTC_B]                */ { 1, 5 },
  /* [ChangeCounter::WatlowSafe_A]              */ { 1, 5 },
  /* [ChangeCounter::WatlowSafe_B]              */ { 1, 5 },
  /* [ChangeCounter::DrumAgNonCrit]             */ { 1, 3 },
  /* [ChangeCounter::DrumAgMotorStall]          */ { 1, 1 },
  /* [ChangeCounter::MainBlowerCrit]            */ { 1, 1 },
  /* [ChangeCounter::BypassStuck]               */ { 1, 3 },
  /* [ChangeCounter::DrumAgCritical]            */ { 1, 1 },
  /* [ChangeCounter::ExhaustBlowerCrit]         */ { 1, 1 },
  /* [ChangeCounter::ExhaustBlowerRuntime]      */ { 0, 0 },
  /* [ChangeCounter::MainBlowerRuntime]         */ { 0, 0 },
  /* [ChangeCounter::BeanFrontProbePreheat]     */ { 1, 5 },
  /* [ChangeCounter::PreheatOverheat]           */ { 3, 3 },
  /* [ChangeCounter::TrayFull]                  */ { 3, 1 },
  /* [ChangeCounter::TrayNotPresent]            */ { 0, 0 },
  /* [ChangeCounter::BluCoolingTrayMotorFault]  */ { 1, 3 },
  /* [ChangeCounter::BeanLoadMotorFault]        */ { 1, 3 },
  /* [ChangeCounter::BeanSlideMotorFault]       */ { 1, 3 },
  /* [ChangeCounter::HeaterBypassMotorFault]    */ { 1, 3 },
  /* [ChangeCounter::HeaterStuckClosedCrit]     */ { 1, 10 },
  /* [ChangeCounter::HeaterStuckOpenCrit]       */ { 1, 10 },
  /* [ChangeCounter::HeaterShortedCrit]         */ { 1, 10 },
  /* [ChangeCounter::HeaterDegradedWarn]        */ { 1, 10 },
  /* [ChangeCounter::HeaterUnexpectedStateWarn] */ { 1, 10 },
  /* [ChangeCounter::HeaterInterlockTrippedWarn]*/ { 1, 60 },

};
// Not a hand-written table: the bound comes from the enum and the single
// initializer zero-fills the rest. The bound lives here rather than in the
// header so the static_assert below has a complete type to measure.
bool MsgTables::_ignorePasses[ size_t(EventID::NumItems) ] = {false};

// Table-size guards.
//
// These tables were converted from designated initializers ([EventID::Foo] = ...)
// to positional ones for GCC, which drops the compiler's guarantee that each row
// sits at the index its label names -- the comments above are now only comments.
// Too many initializers is already a compile error; too few is not, so without
// these a short table becomes an out-of-range read at runtime instead.
//
// These live in a member function because the tables are private. They check
// SIZE, not ORDER: a row inserted in the wrong place keeps the count correct and
// still passes, so event IDs must also be spot-checked end to end.
void MsgTables::_assertTablesMatchEnums(){
  static_assert( sizeof(_eventTable)       / sizeof(_eventTable[0])
                 == size_t(EventID::NumItems),
                 "_eventTable does not have one entry per EventID" );
  static_assert( sizeof(_typeSettings)     / sizeof(_typeSettings[0])
                 == size_t(MsgType::NumItems),
                 "_typeSettings does not have one entry per MsgType" );
  static_assert( sizeof(_typeTable)        / sizeof(_typeTable[0])
                 == size_t(MsgType::NumItems),
                 "_typeTable does not have one entry per MsgType" );
  static_assert( sizeof(_idStatusStr)      / sizeof(_idStatusStr[0])
                 == size_t(IdStatus::NumItems),
                 "_idStatusStr does not have one entry per IdStatus" );
  static_assert( sizeof(_changeCounterData)/ sizeof(_changeCounterData[0])
                 == size_t(ChangeCounter::NumItems),
                 "_changeCounterData does not have one entry per ChangeCounter" );
  static_assert( sizeof(_ignorePasses)     / sizeof(_ignorePasses[0])
                 == size_t(EventID::NumItems),
                 "_ignorePasses does not have one entry per EventID" );
}
