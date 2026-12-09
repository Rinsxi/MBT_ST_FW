// --------------------------------------------------------------------------
//  eStates.inc
//
//  Description: Enum for roaster states
//
//  Bill Fox, 2 September 2025
//
// --------------------------------------------------------------------------
#include <cstddef>
#include <cstdint>
#include <atomic>


  enum E_States {
    ST_RESET                 = 0,
    ST_INITIALIZE            = 1,
    ST_OFFLINE               = 2,
    ST_READY                 = 3,
    ST_PREHEAT               = 4,
    ST_ROAST                 = 5,
    ST_COOL                  = 6,
    ST_SHUTDOWN              = 7,
    ST_ERROR                 = 8,
    ST_STANDBY               = 9,
    ST_PURGE                 = 10,
    ST_PREHEAT_WHILE_COOLING = 11,
    ST_MAX_STATES,
  };


  enum StateGateMask : uint32_t
  {
    ST_RESET_MASK                     =  (1 << ST_RESET)                 ,
    ST_INITIALIZE_MASK                =  (1 << ST_INITIALIZE)            ,
    ST_OFFLINE_MASK                   =  (1 << ST_OFFLINE)               ,
    ST_READY_MASK                     =  (1 << ST_READY)                 ,
    ST_PREHEAT_MASK                   =  (1 << ST_PREHEAT)               ,
    ST_ROAST_MASK                     =  (1 << ST_ROAST)                 ,
    ST_COOL_MASK                      =  (1 << ST_COOL)                  ,
    ST_SHUTDOWN_MASK                  =  (1 << ST_SHUTDOWN)              ,
    ST_ERROR_MASK                     =  (1 << ST_ERROR)                 ,
    ST_STANDBY_MASK                   =  (1 << ST_STANDBY)               ,
    ST_PURGE_MASK                     =  (1 << ST_PURGE)                 ,
    ST_PREHEAT_WHILE_COOLING_MASK     =  (1 << ST_PREHEAT_WHILE_COOLING) ,
    
    ALL_STATES_GATED_MASK             =  (0x0)                           ,
    ALL_STATES_ELIGIBLE_MASK          =  (0xFFFFFFFF)                    ,
    DEFAULT_STATE_GATE_MASK           =  (ALL_STATES_ELIGIBLE_MASK)      ,
  };