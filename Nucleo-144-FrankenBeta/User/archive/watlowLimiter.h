// ---------------------------------------------------------------------------
// WatlowLimiter.h
//    
// Description: modbus RTU node base class
//
// Created: 10/03/2019 Copenhagen
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "mbComms.h"
#include "systemMonitor.h"

class WatlowLimiter {
public:

  enum WL_STATE {
    WL_OK = 0,
    WL_ERROR,
    WL_OVERLIMIT,
    WL_NRDY
  };

  enum WL_CHANNEL {
    WL_A = 0,
    WL_B = 1,
    WL_MAXCHAN = 2,
    WL_AIR = WL_A,
    WL_AUX = WL_B,
    WL_NONE
  };

                        WatlowLimiter( mbComms *, ModbusVFD::DevSelect, int );
                        ~WatlowLimiter() {};

  char *               name()       { return "Watlow Limiter"; }; 

  static bool          pollRequest();
  static void          resultHandler( void *parameter );

  // --
  WL_STATE             getTemp(WL_CHANNEL, float *);
  WL_STATE             safe(WL_CHANNEL);
  void                 report();
  WL_STATE             selfTest(WL_CHANNEL chan, MsgType const msgType, char *errorMsgBuffer = NULL, int bufferLen = 0);

private:
  static ModbusVFD::DevSelect _node;
  static int            _numChannels;
  static mbComms *      _mb;
  static int            _pollCounter;

  static const int      TC_NC_ERROR_READING = 2000;
  
  static float         _channelTemp[WL_MAXCHAN];    // Channel A = Main Air Heater
  static uint16_t      _channelSafe[WL_MAXCHAN];

};

