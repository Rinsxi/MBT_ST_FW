// --------------------------------------------------------------------------
//  otpFlash.h
//
//  Description: One time program flash module, used for model / serial storage
//
// --------------------------------------------------------------------------

#pragma once
#include <cstddef>
#include <cstdint>

class OtpFlash {
  public:
    enum Error {
      NO_ERROR  = 0,
      ERROR,
      BAD_PARAMETERS,
      HAL_ERROR,
      OTP_BLOCK_LOCKED,
      FLASH_WRITE_FAILED,
      FLASH_LOCK_ERROR,
      OTP_LOCK_FAILED,
    };

    OtpFlash(bool const test = false);
    ~OtpFlash(){};

    // getters  Note they are all static and therefore no object needed
    static Error read(size_t const block, unsigned char **data );
    static Error lock(size_t const block, bool &result);
    static size_t constexpr blockSize(){return 32;};
    static size_t constexpr numBlocks(){return 16;};

    // Setters, requires an object
    Error write(size_t const block, void *data, size_t const count );
    Error lock(size_t const block);

  private:
    static const uint32_t _baseAdr{0x1fff7800U};
    static int constexpr  _otpAdr(int const block) {
      return _baseAdr + blockSize() * block;
    };
    static uint32_t constexpr _lockAdr(int const block) {
      return _baseAdr + blockSize() * numBlocks() + block;
    };
    static bool paramsOK(size_t const block, size_t count ){
      return block < numBlocks() && count <= blockSize();
    };
    static bool paramsOK(size_t const block){
      return block < numBlocks();
    };
    Error writeFlash(uint32_t addr, void const * const data, size_t const count );

    bool _log;
    bool _testMode;
};

