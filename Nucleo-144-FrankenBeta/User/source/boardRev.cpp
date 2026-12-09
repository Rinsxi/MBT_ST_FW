// --------------------------------------------------------------------------
//  boardRev.cpp
//
//  Description: Board revision ID read
//
//  Bill Fox, 24 April 2020
//
// --------------------------------------------------------------------------

#include "boardRev.h"


BoardRev::BoardRev(I2CBus *const bus, uint16_t const i2cAddr) :
  _bus(bus),
  _addr(i2cAddr)
{};

int
BoardRev::rev( int &revision ){
  int     retVal;
  uint8_t result;

  retVal = _bus->write( _addr, 0xff );
  if( Subsystem::SS_OK == retVal ){
    retVal = _bus->read( _addr, &result );
  }
  if( Subsystem::SS_OK == retVal ){
    this->ssPresent(true);
    this->ssEnable(true);
    result &= _mask;
  }else{
  //  If A I/O, this indicates AIO C-1, but must see
  //  that on both the A I/O object and the Control 
  //  object to confirm
    this->ssPresent(false);
  }
  revision = int(result);
  return retVal;
}
