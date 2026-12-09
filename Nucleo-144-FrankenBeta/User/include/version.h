// ---------------------------------------------------------------------------
// version.h
//    
// Description: Firmware version.
//
// EWARM build action scripts


#pragma once

#include "version.inc"
#include "config.h"

#define FW_VERSION_FULL     "BW_" BWCONFIG "-" SEMANTIC_VERSION "-" GIT_VERSION
#define FW_VERSION_SEMANTIC BWCONFIG "-" SEMANTIC_VERSION
#define FW_VERSION_GIT      BWCONFIG "-" GIT_VERSION

#if !defined(FW_DEBUG)
  #define FW_VERSION        FW_VERSION_FULL
  #define FW_VERSION_SHORT  FW_VERSION_SEMANTIC
#else
  #define FW_VERSION        FW_VERSION_GIT
  #define FW_VERSION_SHORT  FW_VERSION_GIT
#endif


class Version {
  public:
    static constexpr char   *versionStr()     {return VER_STR; };
    static constexpr char   *versionShortStr(){return FW_VERSION_SHORT; };
    static constexpr char   *gitHashStr()     {return GIT_VERSION; };

  private:
    // No instantiation
    Version();
};
