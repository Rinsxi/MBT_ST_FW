// --------------------------------------------------------------------------
//  otpFlash.cpp
//
//  Description: One time program flash module, used for model / serial storage
//
// --------------------------------------------------------------------------

#include <ctype.h>

#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_flash.h"

#include "otpFlash.h"
#include "systemMonitor.h"


OtpFlash::OtpFlash(bool const test) :
  _testMode(test),
  _log(false) //DO NOT TURN ON LOGGING unless the config is moved to after init!
              //But, then, the rest of the system won't work because there is no config!!!
{}

OtpFlash::Error 
OtpFlash::read(size_t const block, unsigned char **data ){
  if( !paramsOK(block) ){
    return BAD_PARAMETERS;
  }

  *data = (unsigned char *)_otpAdr(block);

  return NO_ERROR;
}
  
OtpFlash::Error
OtpFlash::write(size_t const block, void *data, size_t const count ){
  if( !paramsOK(block, count) ){
    return BAD_PARAMETERS;
  }

  bool locked;
  // no error check since parameter has been validated
  lock(block, locked);
  if( locked ){
    return OTP_BLOCK_LOCKED;
  }
  return writeFlash( _otpAdr(block), data, count );
}

OtpFlash::Error
OtpFlash::lock(size_t const block){
  if( !paramsOK(block) ){
    return BAD_PARAMETERS;
  }

  unsigned char const x00 = '\0';
  Error retVal = 
    writeFlash( _lockAdr(block), (void *)&x00 , 1 );
  if( NO_ERROR != retVal ){
    return OTP_LOCK_FAILED;
  }
  return NO_ERROR;
}

OtpFlash::Error
OtpFlash::lock(size_t const block, bool &result){
  if( !paramsOK(block) ){
    return BAD_PARAMETERS;
  }

  result = 0x00 == *((unsigned char *)_lockAdr(block));
  return NO_ERROR;
}


// Private functions
OtpFlash::Error
OtpFlash::writeFlash(uint32_t addr, void const * const data, size_t const count ){
  HAL_StatusTypeDef status;
  Error retVal = NO_ERROR;
  
  if(_log){
    g_sysMon->printf("otpFlash: write adr 0x%08x \"", addr );
  }

  // Get access to write the flash
  status = HAL_FLASH_Unlock();
  if( HAL_OK != status ){
    retVal = HAL_ERROR;
  }

  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);

  // Write the bytes
  uint32_t   i;
  for( i = 0; (i < count) && (NO_ERROR == retVal); i++ ){
    if(_log){
      unsigned char c;
      if( isprint(c = ((unsigned char *)data)[i]) ){
        g_sysMon->printf("%c", c );
      }else{
        g_sysMon->printf("\\0x%02x", c );
      }
    }
    if(!_testMode){
      status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, addr + i, ((unsigned char*)(data))[i] );
      if( HAL_OK != status ){
        retVal = FLASH_WRITE_FAILED;
      }
    }
  }
  if(_log){
    if(NO_ERROR != retVal){
      g_sysMon->printf("<HAL_FLASH_ERROR = 0x%08x>\r", HAL_FLASH_GetError() );
    }else{
      g_sysMon->printf("\"\r");
    }
  }

  // Lock flash access
  status = HAL_FLASH_Lock();
  if( (NO_ERROR == retVal) && (HAL_OK != status)){
    retVal = FLASH_LOCK_ERROR;
  }

  return retVal;
}
