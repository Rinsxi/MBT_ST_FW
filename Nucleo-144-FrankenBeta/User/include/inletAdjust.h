// ---------------------------------------------------------------------------
// inletAdjust.h
//
// Description: Inlet Adjust to improve roast stability, header
//
//  Copyright 2022 Bellwether Coffee
//  Author:   Bill Fox
//
// Created: November 14, 2022
// ---------------------------------------------------------------------------
//
// This class is simply to manage the constants required to support adjusting
// the inlet set point. Kiosk class will use these constants in kioskTask to
// implement inlet adjustment strategies
//
// Initally this class uses NvStore to contain the constants, if productized,
// these will merge to the Constants class
//
// Any convenience functions to support the inlet adjustment strategy can be
// included here as well
//

#pragma once

#include <cstddef>
#include <cstdarg>
#include <cstdint>

#include "nvStore.h"


class InletAdjust
{

  InletAdjust(){};

public:

  enum InletAdj {
    // Note, number of parameters must not exceed NvStore::NumInletAdjRegs
    Mode                = 0,
    InitialDropDeltaF   = 1,
    TimeToRise_s        = 2,
    RiseDeltaF          = 3,
    RFU1,
    RFU2,

    NumItems,
  };

  enum InletAdjMode {
    Disable               = 0,

    TwoStepChanges        = 1,
    // At tick 0, drop auxTarget by InitalDropDeltaF
    // At TimeToRise_s, raise auxTarget by RiseDeltaF

    TwoStepTrackProfile   = 2,
    // Same as TwoStepChanges except track profile at TimeToRise_s
    // (Compute a TrackDeltaF of resulting auxTarget at TimeToRise_s
    // minus profile temp, then set auxTarget to profile temp plus
    // TrackDeltaF until end of roast or the auxTarget reaches
    // auxTarget Maximum


    NumModes,
  };


  static_assert( NumItems <= NvStore::NumInletAdjRegs, "Inlet Adjust Parameters\r" );


  // Setters

  // note no commit to nvStore; the kiosk command is the only place these are
  // written and it does the commit. This allows only one commit for the write
  // of all parameters
  static NvError setReg( InletAdj const parameter, int const value )
  {
    NvStore::NvReg reg {NvStore::NvReg( NvStore::Int_InletAdjBase + int(parameter) )};

    return g_nvStore->write( reg, int32_t(value) );
  }

  // Getters

  static int getReg( InletAdj const parameter)
  {
    // Better not to do this so we can read the settings when disabled!
    // Use of these is based on Mode, so they'll never be called in usage
    // when mode is Disable
    if(false)
    {
      // Return 0 if disabled
      int32_t mode    {Disable};
      g_nvStore->read( NvStore::NvReg( NvStore::Int_InletAdjBase + int(mode) ), mode );
      if( Disable == mode )
      {
        return 0;
      }
    }

    // Get the parameter from NvStore
    NvStore::NvReg reg {NvStore::NvReg( NvStore::Int_InletAdjBase + int(parameter) )};

    int32_t returnValue;
    g_nvStore->read( reg, returnValue );
    return returnValue;
  }

};
