// ---------------------------------------------------------------------------
// coolingtray.cpp
//
// Description: Pyra's cooler/bucket combo class
//
//  Copyright 2022 Bellwether Coffee
//  Author:   Tate Mazer
//
// Created: 27-Feb-2023
// ---------------------------------------------------------------------------

#include "coolingTray.h"
#include "config.h"
#include "systemMonitor.h"

const CoolingTray::TrayStatusConst CoolingTray::_TrayStatusConst[] = {
    [static_cast<uint16_t>(CoolingTray::NotSupported)]      = {"Not Supported"    , '?'},
    [static_cast<uint16_t>(CoolingTray::NotPresent)]        = {"Not Present"      , 'N'},
    [static_cast<uint16_t>(CoolingTray::Present)]           = {"Present"          , 'P'},
    [static_cast<uint16_t>(CoolingTray::PresentFull)]       = {"Present Full"     , 'F'},
    [static_cast<uint16_t>(CoolingTray::PresentEmpty)]      = {"Present Empty"    , 'E'}
};



CoolingTray::CoolingTray( Opto  *traySensor, bool trayPresentIsTrue, Opto *bucketSensor, bool bucketPresentIsTrue )
  : 
  _trayPresentIsTrue(trayPresentIsTrue),
  _bucketPresentIsTrue(bucketPresentIsTrue)
{
  if(traySensor){
    _traySensor = traySensor;
  } 
  if(bucketSensor){
    _bucketSensor = bucketSensor;
  }
  // get status from nvstore
  int32_t statusReadFromNvStore;
  if (g_nvStore->read( NvStore::Status_TrayFull, statusReadFromNvStore) == NvError::Success )
  {
    _status = static_cast<TraySensorStatus>(statusReadFromNvStore);
  }
  else{
    g_sysMon->printf("Tray Status flash read failure: %c\r", getStatusChar() );
  }
};


//-------------------------------------------
//Get the status of the tray based on its sensor
CoolingTray::TraySensorStatus CoolingTray::getStatus(bool printStatusStr)
{
  CoolingTray::TraySensorStatus status;

  status = _traySensor ? _trayStatus() : NotSupported;

  // Always print the real tray status string
  if ( printStatusStr )
  {
    g_sysMon->printf( "Tray Status:%s\r", _TrayStatusConst[status].statusStr);
  }
  return status;
}

CoolingTray::TraySensorStatus CoolingTray::getBucketStatus(bool printStatusStr)
{
  CoolingTray::TraySensorStatus status;

  status = _bucketSensor ? _bucketStatus : NotSupported;

  // Always print the real tray status string
  if ( printStatusStr )
  {
    g_sysMon->printf( "Bucket Status:%s\r", _TrayStatusConst[status].statusStr);
  }
  return status;
}

//-------------------------------------------
//Get the status of the tray based on its sensor and return the char.
char CoolingTray::getStatusChar( void )
{
  CoolingTray::TraySensorStatus status;

  status = _trayStatus();

  return  _TrayStatusConst[status].statusChar;

}

char CoolingTray::getBucketStatusChar( void )
{
  CoolingTray::TraySensorStatus status;

  status = _bucketStatus;

  return  _TrayStatusConst[status].statusChar;

}

void CoolingTray::pollTask( )
{
  if( _traySensor )
  {
    if(not trayIsPresent() ){
      _status = NotPresent;
    }

    //If the tray was just replaced, assume it was emptied
    if( NotPresent == _status && trayIsPresent() ){
      _status = PresentEmpty;
      if(g_nvStore->write( NvStore::Status_TrayFull, static_cast<uint32_t>(_status), true) != NvError::Success){
        g_sysMon->printf("Tray Status flash write failure: %c\r", getStatusChar() );
      }
      g_sysMon->event( MsgType::AST, EventID::TrayNotPresent , this->getStatus() == CoolingTray::NotPresent,  0 );
      g_sysMon->event( MsgType::AST, EventID::TrayFull, this->getStatus() == CoolingTray::PresentFull,  0 );
    }
  }
  else
  {
    _status = CoolingTray::NotSupported;
  }
   
  if ( _bucketSensor ){
    if( bucketIsPresent() ) {
      _bucketStatus = Present;
    } else {
      _bucketStatus = NotPresent;
    }
  }else{
    _bucketStatus = NotSupported;
  }
}

bool
CoolingTray::trayIsPresent()
{
  return _trayPresentIsTrue
    ? DigitalInput::HIGH == _traySensor->state()
    : DigitalInput::LOW  == _traySensor->state()
    ;
}

bool
CoolingTray::bucketIsPresent()
{
  if (!_bucketSensor) return false;
  return _trayPresentIsTrue
    ? DigitalInput::HIGH == _bucketSensor->state()
    : DigitalInput::LOW  == _bucketSensor->state()
    ;
}
