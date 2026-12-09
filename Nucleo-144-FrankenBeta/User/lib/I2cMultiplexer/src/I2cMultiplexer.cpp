/**
 *
 **/
     

#include "I2cMultiplexer.h"
#include "subsystem.h"
#include <stdint.h>

uint8_t  I2cMultiplexer::readStatus(){
  uint8_t data = 0xFF;
  // if the function returns 0xFF then something went wrong
  _i2c->read(_addr << 1, &data, 1);

  return data;
}

bool I2cMultiplexer::selectChannel(I2cMultiplexer::Channel channel){
  uint8_t value = channel;
  int errorCode = _i2c->write(_addr << 1, &value, 1);
  return errorCode == Subsystem::SS_OK;
}


