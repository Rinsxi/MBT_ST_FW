// ---------------------------------------------------------------------------
// nvStore.h
//    
// Description: Non-volatile store, base interface class
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 26-June-2020
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdarg>
#include <cstdint>

enum class NvError {
  Success       = 0,
  InvalidReg    = 1,
  UnlockError   = 2,
  LockError     = 3,
  WriteBusy     = 4,
  WriteError    = 5,
  EraseError    = 6,
  SystemError   = 7,
  InvalidBit    = 8,
};

class NvStore{
public:

  NvStore(){};
  ~NvStore(){};

  static const size_t NumRegisters    {128};
  static const size_t NumEventRegs    {16};
  static const size_t NumInletAdjRegs {6};

  enum NvReg {
    FirstReg              = 0,
    // Use the first eight slots for any single item registers
    Int_testRegister          = FirstReg,
    Int_altitudeFeet          = 1,
    Int_testMode              = 2,
    Int_roasterOptions        = 3,
    Int_preheatRampWaitS      = 4,
    Int_coolDurationS         = 5,
    Unused_placeholder        = 6, //needed to keep spacing after moving Int_tcConsecutiveErrors

    Int_FastCoolerBlowerSpeed,
    Int_FlowReversalCompCoolerBlowerSpeed,
    Int_fixedTimeCoolingSeconds,
    
    Status_TrayFull,

    //Do not insert new registers here
     
    SystemMonitorBase,              // leave space before sysMon occupies lower registers
                                    //    want to keep sysMon contiguous as it grows without
                                    //    taking of lots of space for efficiency
    b_EventFailFlag,
    b_EventFailFlagEnd    = b_EventFailFlag + NumEventRegs - 1,

    Int_tcOffsetFbase,
    Last_tcOffsetF        = Int_tcOffsetFbase + 16 - 1, // Always reserve 16 slots for TCs

    Int_InletAdjBase,
    Last_InletAdj         = Int_InletAdjBase + NumInletAdjRegs - 1,

    IntInputVoltage,

    Int_CoolerBlowerAmbientTempOffsetF,
    Int_BluTrayHomeOffset,
    Int_CoolerBlowerFixedTempTargetF,

    Int_MainBlowerChipFreeze,
    Int_ExhaustBlowerOneChipFreeze,
    Int_ExhaustBlowerTwoChipFreeze,

    Int_tcConsecutiveErrors,

    Int_ManufacturingDate,

   // INSERT NEW REGISTERS HERE AND ONLY HERE
   // Insert new registers above this line, before NumNvRegActive

    NumNvRegActive,                 // So we only work on the valid registers
    NumNvReg              = NumRegisters, // Number of float registers
  };
  static_assert( NvReg::NumNvRegActive < NvReg::NumNvReg, "Too many flash registers!" );

  virtual NvError read( NvReg const, float    &f ){ f = 0.0; return NvError::SystemError;};
  virtual NvError read( NvReg const, int32_t  &i ){ i = 0;   return NvError::SystemError;};
  virtual NvError read( NvReg const, uint32_t &u ){ u = 0;   return NvError::SystemError;};

  virtual NvError write( NvReg const, float    const, bool const commit = false ){ return NvError::SystemError;};
  virtual NvError write( NvReg const, int32_t  const, bool const commit = false ){ return NvError::SystemError;};
  virtual NvError write( NvReg const, uint32_t const, bool const commit = false ){ return NvError::SystemError;};

#if !defined(__ICCARM__)
    // On arm-none-eabi int32_t is long, so int is a distinct type and callers
    // passing int would otherwise be ambiguous; these forwarders resolve it.
    // IAR's int32_t IS int, where the same declarations collapse onto the
    // int32_t overloads above and are rejected as redeclarations (Pe403).
    NvError read(  NvReg const r, int &i ){ int32_t v; auto e = read(r, v);  i = v; return e; }
    NvError write( NvReg const r, int const v, bool const commit = false ){ return write(r, static_cast<int32_t>(v), commit); }
#endif
  virtual NvError commit(){ return NvError::SystemError;};

  NvError writeBit( NvReg const, unsigned int bit, bool, bool commit = false );
  NvError readBit( NvReg const, unsigned int bit, bool & );

protected:
  bool regValid( NvReg const reg ){ return (reg < NvReg::NumNvRegActive);};

private:

};

// Define once here instead everywhere its used.
extern NvStore * g_nvStore;
