// ---------------------------------------------------------------------------
// coolingtray.h
//
// Description: Pyra's cooler/bucket combo class
//
//  Copyright 2022 Bellwether Coffee
//  Author:   Tate Mazer
//
// Created: 27-Feb-2023
// ---------------------------------------------------------------------------


#pragma once

#include "digitalInput.h"
#include "opto.h"
#include "options.h"
#include "systemMonitor.h"
#include "nvStore.h"


class CoolingTray
{
public:

  enum TraySensorStatus {
        NotSupported    = 0,
        NotPresent      = 1,
        Present         = 2,
        PresentFull     = 3,
        PresentEmpty    = 4, 

        NumItems,
    };

    CoolingTray( Opto *traySensor, bool trayPresentIsTrue, Opto *bucketSensor, bool bucketPresentIsTrue );

    ~CoolingTray() {};

    TraySensorStatus getStatus(bool printStatusStr = false);
    TraySensorStatus getBucketStatus(bool printStatusStr = false);
    char getStatusChar( void );
    char getBucketStatusChar( void );

    void fill()
    {
      _status = PresentFull;

      if(g_nvStore->write( NvStore::Status_TrayFull, static_cast<int32_t>(_status), true) != NvError::Success){
        g_sysMon->printf("Tray Status flash write failure: %c\r", getStatusChar() );
      }
    };

    void empty(){ 
      _status = (PresentFull == _status) ? PresentEmpty : _status; 

      const int32_t status_int = int32_t(_status);
      if(g_nvStore->write( NvStore::Status_TrayFull, status_int, true) != NvError::Success){
        g_sysMon->printf("Tray Status flash write failure: %c\r", getStatusChar() );
      }
    };

    void pollTask();

    bool trayIsPresent();
    bool bucketIsPresent();
private:

    struct TrayStatusConst{
      char *statusStr;
      char statusChar;
    };

    Opto          *_traySensor {nullptr};
    Opto          *_bucketSensor {nullptr};
    static  TrayStatusConst const  _TrayStatusConst[ NumItems ];

    TraySensorStatus  _status {NotPresent}; 
    TraySensorStatus  _trayStatus(){ return _status; };

    TraySensorStatus  _bucketStatus {NotPresent}; 

    bool              _trayPresentIsTrue;
    bool              _bucketPresentIsTrue;
};
