// --------------------------------------------------------------------------
//  tcBoard.cpp
//
//  Description: six channel i2c thermocouple board
//
//  Bill Fox, 2 January 2021
//
// --------------------------------------------------------------------------

#include "tcBoard.h"

TcBoard::TcBoard( I2CBus * const bus ) :
  _bus(bus)
{
  for( int ch = FirstChannel; ch < NumChannels; ch++){
    _device[ch] = new MCP960x( channelStr(Channel(ch)), bus, nodeAdr[ch], _tcType );
  };
};

TcBoard::~TcBoard()
{
  for( int ch = FirstChannel; ch < NumChannels; ch++){
    delete _device[ch];
  };
};

int
TcBoard::thermocoupleTempC( Channel ch, float &tempC ){

  return _device[ch]->thermocoupleTempC(tempC);
};

int
TcBoard::referenceTempC( Channel ch, float &tempC ){

  return _device[ch]->referenceTempC(tempC);
};

int
TcBoard::idVer( Channel ch, int &id, int &version ){
  return _device[ch]->idCheck( id, version );
}

int
TcBoard::reg( Channel ch, MCP960x::Register reg ){
  int data {0};
  _device[ch]->reg( reg, data );
  return data;
}

void
TcBoard::writeExternalStatus( Channel ch, int const value ){
  _device[ch]->writeExternalStatus( value );
}
