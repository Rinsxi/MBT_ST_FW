// --------------------------------------------------------------------------
//  pcf8575.cpp
//
//  Description: i2c io expander
//
//  Tate Mazer, 09 March 2022
//
// --------------------------------------------------------------------------

#include "pcf8575.h"

PCF8575::PCF8575(I2CBus *const bus, uint16_t const i2cAddr) :
  _bus(bus),
  _addr(i2cAddr)
{
  int retVal = this->setWord(0xffff);
  if(Subsystem::SS_OK == retVal){
    this->ssPresent(true);
    this->ssEnable(true);
  }else{
    this->ssPresent(false);
    this->ssEnable(false);
  }
};


int  
PCF8575::getBit( int const bit, bool & bitData ){
  int retVal;
  uint16_t data;

  retVal = getWord(data);
  bitData = (0x1 & (data >> bit));
  return retVal;
}


int
PCF8575::getWord( uint16_t & data ){
  int     retVal;
  uint8_t result[2] {0};
  uint16_t initMask = 0xffff;

  //Set all pins high before reading
  retVal = this->setWord(initMask);
  if( Subsystem::SS_OK == retVal ){

    retVal = _bus->read(_addr,result,2);

    // combine bytes
    data = ( result[1] << 8 ) | (result[0] & 0xff);
  }
  
  return retVal;
}

int
PCF8575::setWord( uint16_t const data ){
  uint8_t buffer[2] {0};

  buffer[0] = data & 0xff;
  buffer[1] = data >> 8;

  return _bus->write(_addr,buffer,2);
}