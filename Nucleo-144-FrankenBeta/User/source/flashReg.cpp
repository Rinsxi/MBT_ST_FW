// ---------------------------------------------------------------------------
// flashReg.cpp
//    
// Description: Flash register file
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 26-June-2020
// ---------------------------------------------------------------------------

#include <cstring>
#include "flashReg.h"

FlashReg::FlashReg() :
  _activePage(nullptr)
{
  _activePage = this->findActivePage();
  std::memcpy( _regCache, _activePage, sizeof(_regCache) );

  // Erase if at last page in sector, so we don't interrupt
  // things when roasting
  if( this->lastPage( _activePage )){
    eraseSector( cHALsector );
    _activePage = cSectorAdr;
    commit();
  }
};

NvError
FlashReg::read( NvReg const reg, float   &f ){
  if( not this->regValid(reg) ){
    return NvError::InvalidReg;
  }
  f = _regCache[reg].f;
  return NvError::Success;
}

NvError
FlashReg::read( NvReg const reg, uint32_t &u ){
  if( not this->regValid(reg) ){
    return NvError::InvalidReg;
  }
  u = ~ _regCache[reg].u;
  return NvError::Success;
}

NvError
FlashReg::read( NvReg const reg, int32_t &i ){
  if( not this->regValid(reg) ){
    return NvError::InvalidReg;
  }
  i = ~ _regCache[reg].i;
  return NvError::Success;
}

NvError
FlashReg::write( NvStore::NvReg const reg, float const f, bool const doCommit ){
  if( not this->regValid(reg) ){
    return NvError::InvalidReg;
  }

  _regCache[reg].f    = f;

  if( doCommit ){
    return this->commit();
  }
  return NvError::Success;
}

NvError
FlashReg::write( NvStore::NvReg const reg, uint32_t const u, bool const doCommit ){
  if( not this->regValid(reg) ){
    return NvError::InvalidReg;
  }

  _regCache[reg].u    = ~ u;

  if( doCommit ){
    return this->commit();
  }
  return NvError::Success;
}

NvError
FlashReg::write( NvStore::NvReg const reg, int32_t const i, bool const doCommit ){
  if( not this->regValid(reg) ){
    return NvError::InvalidReg;
  }

  _regCache[reg].i    = ~ i;

  if( doCommit ){
    return this->commit();
  }
  return NvError::Success;
}

NvError
FlashReg::commit(){
  NvError           err    {NvError::Success};
  HAL_StatusTypeDef halErr {HAL_OK};

  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | 
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
  do{
    // Get to our new page
    if( not this->flashCanBeWritten() ){
      if( this->lastPage(_activePage) ){
        err = this->eraseSector( cHALsector );
        _activePage = cSectorAdr;
        if( NvError::Success != err ){
          break;
        }
      }else{
        _activePage += _pageSize;
      }
    }

    // Write the cache to the new page
    if( HAL_OK != HAL_FLASH_Unlock()){
      err = NvError::UnlockError;
      break;
    }
    for( int i = NvStore::FirstReg; i < NvReg::NumNvRegActive; i++ ){
      if( HAL_OK != HAL_FLASH_Program(
            FLASH_TYPEPROGRAM_WORD, 
            (uint32_t)&(((Item *)_activePage)[i].u), 
            _regCache[i].u )
        ){
        err = NvError::WriteError;
        break;
      }
    }
    halErr = HAL_FLASH_Lock();  // Want to try to lock even if write failed
    if( (NvError::Success != err) || (HAL_OK != halErr) ){
      break;
    }

    err = NvError::Success;
  }while(false);

  return err;
}
//
// local functions
//
NvError
FlashReg::eraseSector( uint32_t const sector){
  uint32_t          sectorError {0};
  HAL_StatusTypeDef halErr {HAL_ERROR};

  NvError           err {NvError::SystemError};

  FLASH_EraseInitTypeDef  eraseInit {0};
  eraseInit.TypeErase     = FLASH_TYPEERASE_SECTORS;
  eraseInit.Sector        = sector;
  eraseInit.NbSectors     = 1;
  eraseInit.VoltageRange  = FLASH_VOLTAGE_RANGE_3;

  do{
    if( HAL_OK != HAL_FLASH_Unlock()){
      err = NvError::UnlockError;
      break;
    };

    if( HAL_OK != HAL_FLASHEx_Erase(&eraseInit, &sectorError) ){
      err = NvError::EraseError;
    }

    halErr = HAL_FLASH_Lock();
    if( (HAL_OK != halErr) && (err == NvError::Success) ){
      err = NvError::LockError;
      break;
    }
    err = NvError::Success;
  }while(false);
  return err;
}
    


char *
FlashReg::findActivePage(){
  char * pageAdr {cSectorAdr};
  int i;

  while( (pageAdr + _pageSize) <= this->cNextSector  ){
    for( i = NvStore::FirstReg; i < NvReg::NumNvRegActive; i++ ){
      if( ((Item *)pageAdr)[i].u != 0xffffffffU ){
        break;
      }
    }
    if( NvReg::NumNvRegActive <= i ){
      // we found an empty
      if( not this->firstPage(pageAdr) ){
        // if not the first, then get the first non-empty
        pageAdr -= _pageSize;
      }
      break;
    }
    pageAdr += _pageSize;
  }
  return pageAdr;
}

bool
FlashReg::flashCanBeWritten(){

  // cache  flash Required
  //  0       0       0   
  //  0       1       0
  //  1       0       1   Nope, need to erse to get the 1
  //  1       1       1
  for( int i = NvStore::FirstReg; i < NvReg::NumNvRegActive; i++ ){
    if( (_regCache[i].u & ~((Item *)_activePage)[i].u) != 0 ){
      return false; // We found at least one bit that can't be written
    }
  }
  return true;
}

