/* I2cMultiplexer.h
//
// This object provides an interface to the PCA9540 I2C I2cMultiplexer 
// 
// we use this chip to interface with BLDC motor driver chips that share a bus and address
//
//   @author Pierre V. Baudin
//   @date 12-27-2023
*/


#pragma once

#include <cstdint>
#include <stdint.h>
#include "i2cBus.h"


// this object is for the PCA9540 i2c mux chip


class I2cMultiplexer
{
public:

  enum Channel : uint8_t 
  {
    CHANNEL_0 = 0b100,
    CHANNEL_1 = 0b101,
    ALL_OFF   = 0b110
  };

  I2cMultiplexer(){}

  I2cMultiplexer(I2CBus * i2cBus):_i2c{i2cBus} {   }
  
  void init(I2CBus * i2cBus){_i2c = i2cBus;};

  uint8_t readStatus();

  bool selectChannel(Channel channel);

private:

  I2CBus * _i2c;
  
  uint16_t _addr = 0xF0;
};
