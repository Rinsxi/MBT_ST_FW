// --------------------------------------------------------------------------
//  tcBoard.h
//
//  Description: six channel i2c thermocouple board, header
//
//  Bill Fox, 2 January 2021
//
// --------------------------------------------------------------------------
#pragma once
#include <cstddef>
#include <cstdint>
#include <atomic>

#include "i2cBus.h"
#include "mcp960x.h"

class TcBoard {
  public:

  enum Channel {
    Ch0, J3 = Ch0,
    FirstChannel = Ch0,
    Ch1, J5 = Ch1,
    Ch2, J9 = Ch2,
    Ch3, J2 = Ch3,
    Ch4, J6 = Ch4,
    Ch5, J8 = Ch5,
    NumChannels,
  };

  int thermocoupleTempC( Channel, float &); // returns Subsystem::SS_Returns
  int referenceTempC( Channel, float &); // returns Subsystem::SS_Returns
  int idVer( Channel ch, int &id, int &version );
  int reg( Channel, MCP960x::Register );  // get an MCP960x Register
  void writeExternalStatus( Channel, int const value );
  char * busName() const {
    return _bus->ssName();
  }
  char *tcName ( Channel ch ) const {
    return _device[ch]->ssName();
  }
  unsigned int retryCount( Channel const ch, bool const clearCount ){
    return _device[ch]->retryCount( clearCount );
  };


  TcBoard( I2CBus * const);
  ~TcBoard();

  char * channelStr( Channel channel) const{
    switch(channel) {
      // SR1-Main Board
      case Ch0:   return "BYPEXT:J40-5,6";
      case Ch1:   return " INLET:J40-3,4";
      case Ch2:   return "COOLER:J40-1,2";
      case Ch3:   return "HEATER:J39-5,6";
      case Ch4:   return "  BEAN:J39-3,4";
      case Ch5:   return "  DRUM:J39-1,2";
      // TC Board Connectors
      // case Ch0:   return "Ch0-J3";
      // case Ch1:   return "Ch1-J5";
      // case Ch2:   return "Ch2-J9";
      // case Ch3:   return "Ch3-J2";
      // case Ch4:   return "Ch4-J6";
      // case Ch5:   return "Ch5-J8";
      default:    return "Invalid";
    };
  }

  private:

  const uint16_t nodeAdr[NumChannels] = {
    [J3] = 0x60 << 1,
    [J5] = 0x61 << 1,
    [J9] = 0x63 << 1,
    [J2] = 0x64 << 1,
    [J6] = 0x66 << 1,
    [J8] = 0x67 << 1,
  };

  MCP960x::TC_TYPE const
            _tcType = MCP960x::TYPE_K;

  I2CBus    *_bus;
  MCP960x   *_device[NumChannels];

};
