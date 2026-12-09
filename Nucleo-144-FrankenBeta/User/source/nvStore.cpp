// ---------------------------------------------------------------------------
// nvStore.cpp
//    
// Description: Non-volatile store, base interface class
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 26-June-2020
// ---------------------------------------------------------------------------

#include "nvStore.h"

NvError
NvStore::writeBit( NvReg const base, unsigned int bit, bool value, bool const commit ){
  NvError rc;
  NvReg     reg     = NvReg( base + (bit / 32) );
  uint32_t  bitMask = 1 << (bit % 32);
  uint32_t  regData;
  rc = this->read( reg, regData );
  if( NvError::Success != rc ){
    return rc;
  }
  value ?
      regData |= bitMask
    : regData &= ~bitMask;

  return this->write( reg, regData, commit );
}

NvError
NvStore::readBit( NvReg const base, unsigned int bit, bool &value ){
  NvError rc;
  NvReg     reg     = NvReg( base + (bit / 32) );
  uint32_t  bitMask = 1 << (bit % 32);
  uint32_t  regData;
  rc = this->read( reg, regData );
  if( NvError::Success != rc ){
    return rc;
  }
  value = 0 != (regData & bitMask);
  return NvError::Success;
}
