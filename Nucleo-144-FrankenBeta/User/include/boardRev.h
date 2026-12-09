// --------------------------------------------------------------------------
//  boardRev.h
//
//  Description: A I/O board revision ID read
//
//  Bill Fox, 25 April 2020
//
// --------------------------------------------------------------------------

#pragma once
#include <cstddef>
#include <cstdint>
#include "config.h"
#include "i2cBus.h"

class BoardRev : Subsystem {
  public:


    BoardRev(I2CBus * const, uint16_t const i2cAddr);
    ~BoardRev(){};

    int     rev( int &revision);

  private:
    I2CBus            *_bus;
    uint16_t          _addr;
    static int const  _mask {0x1f}; //mask is same for A I/O & Control
};

