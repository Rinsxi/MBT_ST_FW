// ---------------------------------------------------------------------------
// ModWatlow.h
//    
// Description: Watlow Specific controls for modbus RTU.
//
// Created: 9/27/2019
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "comms.h"
#include "constants.h"
#include "modbusVFD.h"
#include "ModDevice.h"

class ModWatlow : public ModDevice {
public:

  ModWatlow( int Channels );
  ~ModWatlow() {};

  ModbusVFD::RValue     startCommand( ModCommand * );
  ModbusVFD::MessageRet checkResult( const uint8_t *, int );
  int 			            initialize();
  int			              selftest();
  ModbusVFD::RegType    getRegType( uint16_t ); 
  int                   getConfigReg( int ); 
  ModValue              getConfigVal( int ); 
  bool                  isRunning();
 
  bool                  isNull() { return false; }
  int                   speed() { return -1; }
  char *                name()  { return _name; } 

  friend class WatlowLimiter;

private:
  // components
  uint8_t        _mbAddr = ModbusVFD::NODE_WATLOWCONTROLLER;
  char *         _name = "Watlow RMC";
	int            _numChannels;
	int            _errorState;
	uint16_t            _modbusOffset;

  // private member functions

  // -- constants
    static const uint16_t MBWAT_RD_LIMIT_A_HTR_REG = 744; // Position A/Map 1
    static const uint16_t MBWAT_RD_LIMIT_B_HTR_REG = 774;  // Position B
    static const uint16_t MBWAT_RD_LIMIT_SAFE      = 1667;

    static const uint16_t MBWAT_RD_TEMP_A_HTR_REG = 360;
    static const uint16_t MBWAT_RD_TEMP_B_HTR_REG = 450;

    static const uint16_t MBWAT_WR_SETLIMIT_A_REG = 726;
    static const uint16_t MBWAT_WR_SETLIMIT_B_REG = 756;
    
    static const uint16_t MBWAT_WR_CLRLIMIT_A_REG = 720;
    static const uint16_t MBWAT_WR_CLRLIMIT_B_REG = 750;

    static const uint32_t    MBWAT_TEMP_LIMIT_A   = 1050;
    static const uint32_t    MBWAT_TEMP_LIMIT_B   = 675;

    static const uint32_t    MBWAT_TEMP_MAX_A     = 1050;
    static const uint32_t    MBWAT_TEMP_MAX_B     = 675;

};
