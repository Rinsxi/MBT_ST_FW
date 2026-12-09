// ---------------------------------------------------------------------------
// modbus.h
//    
// Description: modbus RS-485 interface to VFD.
//
// Created: 9/27/2016
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "comms.h"
#include "constants.h"

class Modbus : public Comms {
public:


  // -- constants
  static const uint8_t txNumAdr = 1;    // # modules

  static const uint8_t mbReadReg = 3;
  static const uint16_t mbRdStatus = 6 - 1;
    //static const uint16_t mbRdSpeed = 7 - 1;

  static const uint8_t mbWriteReg = 6;
  static const uint16_t mbWrCmd = 1 - 1;
  static const uint16_t mbOperation = 0x01;
  static const uint16_t mbWrSpeed = 2 - 1;

  static const uint8_t mbTxMsgLen = 8;
  static const uint8_t mbRdRespLen = 7;
  static const uint8_t mbWrRespLen = 8;

  static const uint8_t numRegs = 1;

  Modbus();
  ~Modbus() {};

  void pollCmd(char* cmd);
  bool doCommand( int cmd, char *cmdStr, int value );
  bool isRunning();
  int  speed() { return _speed; }

private:
  // components
  uint16_t _operation;
  int       _speed;

  // private member functions
  uint16_t CRC16(const uint8_t *nData, uint16_t wLength);
  void constructTxMsg(char*, uint8_t, uint8_t, uint16_t, uint16_t);
};
