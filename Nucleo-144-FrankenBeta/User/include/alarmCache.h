// ---------------------------------------------------------------------------
// alarmCache.h
//
// Description: Cache for SystemMonitor alarms, separated from NvStore cache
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

#include "msgTables.h"
#include "nvStore.h"
#include "bit32.h"

class AlarmCache {
public:

  enum Status
  {
    Success     = 0,
    Range,
  };

  AlarmCache( NvStore *nvs);
  ~AlarmCache();

  // Setter(s)
  //

protected:

  Status writeAlarmBit( 
      EventID const id,
      bool const    value,
      bool const    commit = false
      );

  // Getter(s)
  //
  Status readAlarmBit(
      EventID const id,
      bool          &value
      );

private:

  // Class variables
  //
  NvStore *     _nvs        {nullptr};
  // The alarm cache
  uint32_t *    _cacheArray {nullptr};

  // Constants
  size_t const  MaxBit      {size_t(EventID::NumEvents)};
  size_t const  NumWords    {size_t(EventID::NumEventIndex)};
};
