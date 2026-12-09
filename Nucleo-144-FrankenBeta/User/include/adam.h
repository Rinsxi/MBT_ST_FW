// ---------------------------------------------------------------------------
// adam.h
//    
// Description: adam RS-485 interface to ADAM-4018+
//
// Created: 23-Mar-2018
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "comms.h"
#include "constants.h"

class Adam : public Comms {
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

  static const uint8_t mbTxMsgLen = 5;  // Changed for ADAM
  static const uint8_t mbRdRespLen = 9; // Changed for ADAM
  static const uint8_t mbWrRespLen = 8; // Changed for ADAM

  static const uint8_t numRegs = 1;

  Adam();
  ~Adam() {};

  void pollCmd(char* cmd);
  bool doCommand( int cmd, char *cmdStr, int value );
  bool isRunning();
  void resultStr(const char *str, size_t len); // Get the ADAM response
  static void deviceChannel(const uint8_t index, uint8_t &device, uint8_t &channel){
    device  = _devAdr(index);
    channel = _devChannel(index); 
  }

private:
  static int                _numChannels;
  static int const          _channelsPerDevice            = 8;
  static uint8_t constexpr  _devAdr(uint8_t channel)      {return channel / _channelsPerDevice + 1;};
  static uint8_t constexpr  _devChannel(uint8_t channel)  {return channel % _channelsPerDevice;};


  // components
  uint16_t          _operation;
  int               _activeChannel;
  volatile int      _netMessageCount;

  // private member functions
  void constructTxMsg(char*, uint8_t, uint8_t );
};
