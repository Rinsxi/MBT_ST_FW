// ---------------------------------------------------------------------------
// bit32.h
//
// Description: Bit routines for 32 bit int's, header
//
//  Copyright 2022 Bellwether Coffee
//  Author:   Bill Fox
//
// Created: 18-Oct-2022
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdarg>
#include <cstdint>

class Bit32{
public:

  enum Status {
    Success   = 0,
    Range,          // bit out of range
  };


private:
  // Do not allow objects
  Bit32(){};

public:
  // Setter
  //
  // Set a bit in the passed array, bit being the 0 based bit position
  // in the array of 32 bit integers.
  // Bits start at 0 and with array entry 0, i.e. array[0] LSB is bit 0
  // Array passed must have (maxBit % 32) members
  //
  static Status writeBit(
      uint32_t * const    array,
      unsigned int const  bit,
      unsigned int const  maxBit,
      bool const          bitValue
      );

  // Getter
  //
  // Read a bit from the passed array, addressing as in writeBit
  static Status readBit(
      uint32_t *          array,
      unsigned int const  bit,
      unsigned int const  maxBit,
      bool                &bitValue
      );

};





