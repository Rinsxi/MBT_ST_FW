#include "alarmCache.h"

AlarmCache::AlarmCache( NvStore *nvs) :
  _nvs( nvs )
{
  // create the blank cache
  _cacheArray= new uint32_t[ NumWords ] {0};

  for( size_t i = 0; i < NumWords; i++ )
  {
    // Initialize the array to mache the nvStore
    uint32_t reg {0};
    _nvs->read( NvStore::NvReg(NvStore::b_EventFailFlag + i), reg );
    _cacheArray[i] = reg;
  }
}

AlarmCache::~AlarmCache()
{
  delete[] _cacheArray;
}

AlarmCache::Status
AlarmCache::writeAlarmBit(
    EventID const id,
    bool const    value,
    bool const    commit
    )
{
  if( size_t(id) >= MaxBit )
  {
    return Range;
  }

  // Write the cache
  Bit32::writeBit( _cacheArray, size_t(id), MaxBit, value );

  // If we need to commit, update the NvStore
  if( commit )
  {
    _nvs->writeBit( NvStore::b_EventFailFlag, size_t(id), value, true );
  }

  return Success;
}

AlarmCache::Status
AlarmCache::readAlarmBit(
      EventID const id,
      bool          &value
    )
{
  if( size_t(id) >= MaxBit )
  {
    return Range;
  }

  Bit32::readBit( _cacheArray, size_t(id), MaxBit, value );

  return Success;
}
