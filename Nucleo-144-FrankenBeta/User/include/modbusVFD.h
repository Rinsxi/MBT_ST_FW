// ---------------------------------------------------------------------------
// modbusVFD.h
//    
// Description: modbus rtu RS-485 overarching configuration
//
// Created: 9/27/2016
// Refactored: 8/13/2019 Copenhagen
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "comms.h"
#include "constants.h"

class ModbusVFD {
public:

  // -- constants
   enum DevSelect {
	  MAIN_BLOWER,
	  DRUM_AGITATOR,
	  WATLOW_LIMITER,
	  MAX_NODES,
  };

  enum Command {
    NONE=0,
    VERS,
    RESET,
    STATUS,
    START,
    STOP,
    SETSPEED,
    FORWARD,
    REVERSE,
    READ,
    WRITE,
    STATUS2,
    GETDIRECTION,
    GETSPEED,
    GETCURRENT,
    GETRPM,
    UNKNOWN
  };

  enum RValue {
    SUCCESS=0,
    NOT_AVAIL=-1,
    PENDING_ERROR=-2
  };

  enum RegType {
    REGNONE=0,
    F32T,
    U16T
  };

  enum MessageRet {
    MSG_WAITING=0,
    MSG_OK,
    MSG_DEVERROR,
    MSG_COMMERROR,
    MSG_TIMEOUT
  };

  enum Func {
    MB_RD_U16T=0,
    MB_RD_F32T=1,
    MB_WR_U16T=2,
    MB_WR_F32T=3
  };

  typedef bool (*SimpleRequestor)(void);
  typedef void (*SimpleObserver) (void *parameter);
 
 // note setup assumption that finding a dev at node address below defines type and use,
  static const uint8_t NODE_NONE = 0;
  static const uint8_t NODE_MAINBLOWEREATON = 1;
  static const uint8_t NODE_MAINBLOWERGS1 = 2;
  static const uint8_t NODE_DRUMAGITATORGS1 = 3;
  static const uint8_t NODE_WATLOWCONTROLLER = 4;
  
  static const uint8_t MB_RD_U16T_FUNC = 0x03;
  static const uint8_t MB_RD_F32T_FUNC = 0x03;
  static const uint8_t MB_WR_U16T_FUNC = 0x06;
  static const uint8_t MB_WR_F32T_FUNC = 0x10;

  static const uint8_t MB_RD_U16T_RESPLEN = 7;
  static const uint8_t MB_RD_F32T_RESPLEN = 9;
  static const uint8_t MB_WR_U16T_RESPLEN = 8;
  static const uint8_t MB_WR_F32T_RESPLEN = 8;
};

