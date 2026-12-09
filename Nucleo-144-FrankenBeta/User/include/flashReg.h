// ---------------------------------------------------------------------------
// flashReg.h
//    
// Description: Flash register file, header
//
// NOTE:  This code is very dependent on the CPU (Arm Cortex M4) & flash hardware,
//        so it must be considered non-portable
//        To do: Write 64 bits at a time! (Strike that, 32b is largest write)
//
//        This implementation inverts the bits of the int32_t and uint32_t values
//        as stored in flash. The reason is to allow unitialized data for these
//        two types to be zero, more natural starting point, especially for bit 
//        fields.
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
//  Created:  26-June-2020
// ---------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <cstdarg>

#include "stm32f4xx_hal.h"
#include "nvStore.h"

class FlashReg : public NvStore{
public:

  NvError read( NvReg const, float    &f );
  NvError read( NvReg const, int32_t  &i );
  NvError read( NvReg const, uint32_t &u );

  NvError write( NvReg const, float    const, bool const commit = false );
  NvError write( NvReg const, int32_t  const, bool const commit = false );
  NvError write( NvReg const, uint32_t const, bool const commit = false );

  NvError commit();
  NvError eraseFlash(){ return eraseSector(cHALsector); };  // for debug only!

  FlashReg();
  ~FlashReg() {};

private:

  // Next two constants are for the last sector in user flash in STM32F492ZI
  // Note this sector is removed from the flash.icf file so linker won't use
  uint32_t const    cHALsector {FLASH_SECTOR_23};
  char * const      cSectorAdr  { (char *)0x081e0000 };   // Sector 23 of the flash
  size_t const      cSectorSize { 128 * 1024 };           // 128kbyte flash sector, size bytes

  char * const      cNextSector { cSectorAdr + cSectorSize };
  size_t const      _pageSize {sizeof(Item) * int(NvStore::NumNvReg)};

  // Class statee variables

  struct Item {
    union {
      float     f;  // 4 bytes
      uint32_t  u;  // 4 bytes
      int32_t   i;  // 4 bytes
    };
  };

  Item              _regCache[int(NvStore::NumNvReg)] { 0 };
  char *            _activePage;

  // Class local functions
  char *            findActivePage();
  bool              flashCanBeWritten();
  NvError           eraseSector( uint32_t const sector );

  bool constexpr    firstPage( char * const adr ){
    return cSectorAdr == adr;
  };
  bool constexpr    lastPage( char * const adr ){
    return ((adr + _pageSize ) <= cNextSector) && ((adr + 2 * _pageSize) >= cNextSector);
  };
  
};
