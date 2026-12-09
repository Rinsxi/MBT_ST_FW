// ---------------------------------------------------------------------------
// bit32.cpp
//
// Description: Bit routines for 32 bit int's
//
//  Copyright 2022 Bellwether Coffee
//  Author:   Bill Fox
//
// Created: 18-Oct-2022
// ---------------------------------------------------------------------------

#include "bit32.h"

Bit32::Status
Bit32::writeBit(
    uint32_t * const    array,
    unsigned int const  bit,
    unsigned int const  maxBit,
    bool const          bitValue
    )
{
  if( bit > maxBit )
  {
    return Range;
  }

  uint32_t bitMask = 1 << (bit % 32);
  bitValue
    ? array[bit / 32] |= bitMask
    : array[bit / 32] &= ~bitMask;

  return Success;
}

Bit32::Status
Bit32::readBit(
    uint32_t *          array,
    unsigned int const  bit,
    unsigned int const  maxBit,
    bool                &bitValue
    )
{

  if( bit > maxBit )
  {
    return Range;
  }

  uint32_t bitMask = 1 << (bit % 32);

  bitValue = 0 != (array[bit / 32] & bitMask);

  return Success;
}
