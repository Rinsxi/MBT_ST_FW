// --------------------------------------------------------------------------
//  pcf8575.h
//
//  Description: i2c io expander
//
//  Tate Mazer, 09 March 2022
//
// --------------------------------------------------------------------------

#pragma once
#include <cstddef>
#include <cstdint>
#include "config.h"
#include "i2cBus.h"

class PCF8575 : Subsystem {
  public:

    PCF8575(I2CBus * const, uint16_t const i2cAddr);
    ~PCF8575(){};

    // getters
    int  getBit( int const bit, bool & bitData);
    int  getWord( uint16_t & data );

    // setters
    int setWord( uint16_t const data );

  private:
    I2CBus      *_bus;
    uint16_t    _addr;
};