// ---------------------------------------------------------------------------
// msgTables.h
//    
// Description: System health event messege tables, header
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 22-July-2020
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>

enum class MsgType : uint16_t{
  Null              = 0,
  PuttyLog,
    LOG             = PuttyLog,
  Information,
    INFO            = Information,
  AutomaticSelfTest,
    AST             = AutomaticSelfTest,

  // Any of the following types will Queue every event received
  //  by SystemMonitor
  // This allows easy additions, such and subsets, like POST1,
  //  POST2, etc., e.g.
  AlwaysQueueBase,
  PowerOnSelfTest   = AlwaysQueueBase,
    POST            = PowerOnSelfTest,
    POST1,                              // POST1 is POST during Reset
    POST2,                              // POST2 is POST at the end of Reset
    POST3,                              // POST3 is POST at the end of Init
  BuiltInSelfTest,
    BIST            = BuiltInSelfTest,
  Maintenance,
    MAINT           = Maintenance,
    TEST,
  // Any MsgType including and past this
  Invalid,
  NumItems,
};

enum class EventID : uint16_t{
  Log                       = 0,  // 0x0000,0001
  InletTC                   = 1,  // 0x0000,0002
  BeanFrTC                  = 2,  // 0x0000,0004
  BypassTC                  = 3,  // 0x0000,0008
  HtrOutTC                  = 4,  // 0x0000,0010
  BlowerTC                  = 5,  // 0x0000,0020
  CatTC                     = 6,  // 0x0000,0040
  DrumBtmTC                 = 7,  // 0x0000,0080
  TC7op                     = 8,  // 0x0000,0100
  TC8op                     = 9,  // 0x0000,0200
  TC9op                     = 10, // 0x0000,0400
  TC10op                    = 11, // 0x0000,0800
  BnCoolrTC                 = 12, // 0x0000,1000

  Bucket                    = 13, // 0x0000,2000
  BucketFull                = 14, // 0x0000,4000
  watlowTC_A                = 15, // 0x0000,8000
  watlowTC_B                = 16, // 0x0001,0000
  watlowSafe_A              = 17, // 0x0002,0000
  watlowSafe_B              = 18, // 0x0004,0000
  BoardRev                  = 19, // 0x0008,0000
  DigitalOutput             = 20, // 0x0010,0000
  ModBusComm                = 21, // 0x0020,0000
  BeanLoad                  = 22, // 0x0040,0000
  TrayFull                  = 23, // 0x0080,0000
  BeanExit                  = 24, // 0x0100,0000
  DrumAgNonCrit             = 25, // 0x0200,0000
  MainBlowerCrit            = 26, // 0x0400,0000
  Bypass                    = 27, // 0x0800,0000
  BypassLevel3              = Bypass, //          Bypass Level 3 requires tech services attention
  BeanCooling               = 28, // 0x1000,0000
  BypassLevel2              = 29, // 0x2000,0000  Bypass Level 2 should advise user to set machine to Standby to clear error
  ExhaustBlowerCrit         = 30, // 0x4000,0000

  DoNotUse0                 = 31 + 32 * 0,

  CoolBeansInDrum           = 32, // 0x0000,0001 << 32
  BeanFrontProbeProfile     = 33, // 0x0000,0002 << 32
  InterlockBlower           = 34, // 0x0000,0004 << 32
  InterlockMainHeater       = 35, // 0x0000,0008 << 32
  InterlockAuxHeater        = 36, // 0x0000,0010 << 32
  InterlockDrum             = 37, // 0x0000,0020 << 32

  BypassStuck               = 38, // 0x0000,0040 << 32
  DrumAgCritical            = 39, // 0x0000,0080 << 32
  BeanFrontProbePreheat     = 40, // 0x0000,0100 << 32
  RoastCurve                = 41, // 0x0000,0200 << 32
  Hopper                    = 42, // 0x0000,0400 << 32
  BeanConfirmation          = 43, // 0x0000,0800 << 32
  TrayNotPresent            = 44, // 0x0000,1000 << 32
  UnlimitedPreheat          = 45, // 0x0000,2000 << 32
  PreheatTimeout            = 46, // 0x0000,4000 << 32
  PreheatOverheat           = 47, // 0x0000,8000 << 32
  DrumEmpty                 = 48, // 0x0001,0000 << 32
  ChaffCan                  = 49, // 0x0002,0000 << 32
  WaterBottle               = 50, // 0x0004,0000 << 32
  CoolerEmpty               = 51, // 0x0008,0000 << 32
  BeanDropOpen              = 52, // 0x0010,0000 << 32
  BeanDropClosed            = 53, // 0x0020,0000 << 32

  BluCoolingTraySensorFault = 54, 
  BldcInitializationError   = 55, 
  BluLoadFailure            = 56,
  ExhaustBlowerRuntime      = 57,
  MainBlowerRuntime         = 58,
  DrumAgMotorStall          = 59, 
  BeanCoolingTimeout        = 60, 
  BeanCoolingRiseTimeout    = 61, 

  
  BluCoolingTrayMotorFault  = 62, 
  BeanLoadMotorFault        = 63, 
  BeanSlideMotorFault       = 64, 
  HeaterBypassMotorFault    = 65, 

  BluCoolingTrayNotMoving   = 66,

  ExhaustBlowerOneRuntime   = 67,
  ExhaustBlowerTwoRuntime   = 68,


  BeanCoolingWarning1       = 69, 
  BeanCoolingWarning2       = 70, 
  
  RoastFailedToReachTarget  = 71, 
  MainBlowerEffortWarning   = 72, 
  PreheatTimeoutMax         = 73,
  
  HeaterStuckClosedCrit     = 74,
  HeaterStuckOpenCrit       = 75,
  HeaterShortedCrit         = 76,
  HeaterDegradedWarn        = 77,
  HeaterUnexpectedStateWarn = 78,
  HeaterInterlockTrippedWarn = 79,
  CoolingInDrumCompleted    = 80,
  Invalid,

  NumItems,
  NumEvents                 = NumItems - 1,

  DoNotUse1                 = 31 + 32 * 1,
  DoNotUse2                 = 31 + 32 * 2,
  DoNotUse3                 = 31 + 32 * 3,
  DoNotUse4                 = 31 + 32 * 4,
  DoNotUse5                 = 31 + 32 * 5,
  DoNotUse6                 = 31 + 32 * 6,
  DoNotUse7                 = 31 + 32 * 7,

  NumEventIndex             = ((NumEvents - 1) / 32) + 1,
};

enum class IdStatus {
  Pass      = 0,
  Alert     = 1,
  Fail      = 2,
  Invalid,
  NumItems,
};


enum class EventSeverity {
  Unused                      = 0,
  NonBlocking                 = 1 << 0,

  // These are intended as place holders when the end result is to be critical, but
  // we don't have enough testing to confirm it will cause problems
  // When testing for a given event is completed successfully, then we just edit out
  // the "Disable" in mesageTables[]
  PreheatBlockedDisable       = NonBlocking,
  RoastBlockedDisable         = NonBlocking,
  CoolBlockedDisable          = NonBlocking,
  PreheatRoastBlockedDisable  = NonBlocking,
  RoastCoolBlockedDisable     = NonBlocking,

  // Anything non-zero is critical for at least one state
  PreheatBlocked              = 1 << 1,
  RoastBlocked                = 1 << 2,
  CoolBlocked                 = 1 << 3,
  PreheatRoastBlocked         = PreheatBlocked | RoastBlocked,
  RoastCoolBlocked            = RoastBlocked   | CoolBlocked,
  AllBlocked                  = PreheatBlocked | RoastBlocked | CoolBlocked,
  NothingBlocked              = NonBlocking,

  BlockingMask =
    int(PreheatBlocked)
    | int(RoastBlocked)
    | int(CoolBlocked)
    ,

  CriticalNotify              = 1 << 8,
  CriticalPersistent          = 1 << 9,

  AllCritical =
    int(BlockingMask)
    | int(CriticalNotify)
    | int(CriticalPersistent),

  AllMask = int(AllCritical) | NonBlocking,

  Level10                     = 1 << 10,
  Level20                     = 1 << 11,
  Level30                     = 1 << 12,
  Level40                     = 1 << 13,
  Level50                     = 1 << 14,

  LevelMask = 
    int(Level10)
    | int(Level20)
    | int(Level30)
    | int(Level40)
    | int(Level50),
};

class MsgTables {

  public:
    MsgTables(){};
    ~MsgTables(){};


    bool isEventUnused(EventID const eventId);

    void msgTypeEnable( MsgType const msgType, bool const val ){
      size_t mt = size_t(msgType);
      if( mt < size_t(MsgType::NumItems) ){
        _typeSettings[mt].enable = val;
      }
    }
 
    bool msgTypeEnable( MsgType const msgType ){
      size_t mt = size_t(msgType);
      if( mt < size_t(MsgType::NumItems) ){
        return _typeSettings[mt].enable;
      }else{
        return false;
      }
    }
    const char * getEventLevel(EventID eventId);
    
    int getEventSeverity(EventID eventId);

    uint32_t getEventMask(EventID eventID);

  protected:
    char const * msgTypeString( MsgType const type);
    char const * keyString( EventID const );
    char const * idStatusString( IdStatus const );
    char const * verboseString( EventID const, IdStatus const );


    bool alwaysQueue( MsgType msgType ){
      return int(msgType) >= int(MsgType::AlwaysQueueBase);
    }
    // If we must wait for a count, then count and test
    bool ccIncrementAndTest( EventID const, bool const fail, bool const nvsFail);
    void ccResetFail( EventID const );
    void ccResetPass( EventID const );
    // Alert is possible iff a change counter exists
    bool ccExists( EventID const );
    void ccSetPassThreshold(EventID eventId, int threshold);
    void ccSetFailThreshold(EventID eventId, int threshold);
    int ccGetPassThreshold(EventID eventId);
    int ccGetFailThreshold(EventID eventId);
    static bool _ignorePasses [];

//    bool isEventCritical(EventID const Id);
    bool isEventCritical(EventID eventId, EventSeverity severity);
  private:

    enum class ChangeCounter : uint16_t{
      Null = 0,
      TC0,
      TC1,
      TC2,
      TC3,
      TC4,
      TC5,
      TC6,
      TC7,
      TC8,
      TC9,
      TC10,
      TC11,
      BucketFull,
      BeanLoad,
      BeanDropOpen,
      BeanDropClosed,
      BeanExit,
      WatlowTC_A,
      WatlowTC_B,
      WatlowSafe_A,
      WatlowSafe_B,
      DrumAgNonCrit,
      DrumAgMotorStall,
      MainBlowerCrit,
      BypassStuck,
      DrumAgCritical,
      ExhaustBlowerCrit,
      ExhaustBlowerRuntime,
      MainBlowerRuntime,
      BeanFrontProbePreheat,
      PreheatOverheat,
      TrayFull,
      TrayNotPresent,

      BluCoolingTrayMotorFault,
      BeanLoadMotorFault, 
      BeanSlideMotorFault, 
      HeaterBypassMotorFault, 

      HeaterStuckClosedCrit,
      HeaterStuckOpenCrit,
      HeaterShortedCrit,
      HeaterDegradedWarn,
      HeaterUnexpectedStateWarn,
      HeaterInterlockTrippedWarn,

      NumItems,
    };

    struct EventConsts{
      char *key;
      char *verbose[size_t(IdStatus::NumItems)];
      EventSeverity severity;
      ChangeCounter ccIdx;
      uint32_t stateGateMask;
    };

    struct TypeSettings{
      bool enable;
    };

    // Declared without a bound on purpose: the size then comes from the
    // definition's initializer in msgTables.cpp, which lets the static_asserts
    // there catch a table that has drifted out of step with its enum. With the
    // bound declared here instead, a short table is silently zero-filled.
    static char const * const _idStatusStr[];
    static TypeSettings       _typeSettings[];
    static char const * const _typeTable[];
    static EventConsts const  _eventTable[];

    struct ChangeCounterData {
      uint16_t passThreshold;
      uint16_t failThreshold;
      int passCount;
      int failCount;
    };

    static constexpr uint32_t unmask(uint32_t mask) {return ~mask;};

    static ChangeCounterData _changeCounterData[];

    // Compile-time only; never called. See msgTables.cpp.
    static void _assertTablesMatchEnums();
};






