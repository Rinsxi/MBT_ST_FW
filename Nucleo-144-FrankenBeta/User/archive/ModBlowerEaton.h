// ---------------------------------------------------------------------------
// ModBlowerEaton.h
//    
// Description: Eaton VFD Specific controls for modbus RTU.
//
// Created: 9/27/2016
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "comms.h"
#include "constants.h"
#include "modbusVFD.h"
#include "ModDevice.h"

class ModBlowerEaton : public ModDevice {
public:

  ModBlowerEaton();
  ~ModBlowerEaton() {};

  ModbusVFD::RValue     startCommand( ModCommand * );
  ModbusVFD::MessageRet checkResult( const uint8_t *, int );
  void                  receiveComplete(ModbusVFD::MessageRet);
  int 			            initialize();
  int			              selftest();
  ModbusVFD::RegType    getRegType( uint16_t );
  int                   getConfigReg( uint16_t );
  ModValue              getConfigVal( uint16_t ); 

  bool                  isNull() { return false; };
  bool                  isRunning();
  int                   speed() { return _speed; };
  char *                name()  { return _name; }; 
  bool                  getHz(int &hertz) {hertz = 0; return false;};
  bool                  getDir(int &norm) {norm = 0;  return false;};

private:
  // components
  uint16_t       _operation;
  int            _speed;
  char *         _name = "Eaton Main Blower";
  // addy set in device at manufacturing time
  const static uint8_t _mbAddr = ModbusVFD::NODE_MAINBLOWEREATON;

  // -- constants
    static const uint16_t MBE_RD_STATUS = 6 - 1;
    //static const uint16_t MBE_READSPEED = 7 - 1;
      static const uint8_t MBE_RD_STATCOUNT = 1;

    static const uint16_t MBE_WR_CMD = 1 - 1;
      static const uint16_t MBE_OPERATE = 0x01;
    static const uint16_t MBE_WR_SPEED = 2 - 1;

  // private member functions
};
