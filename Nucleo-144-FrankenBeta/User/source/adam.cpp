// ---------------------------------------------------------------------------
// adam.cpp
//    
// Created: Mar 2018
// ---------------------------------------------------------------------------

#include <stdio.h>
#include <stdlib.h>
#include "adam.h"
#include "adComms.h"
#include "v1TempSensor.h"
#include <string.h>
#include "systemMonitor.h"


int Adam::_numChannels;

Adam::Adam()
  : _operation(0), _activeChannel(0), _netMessageCount(0)
{
  _numChannels                    = Constants::numAdamChannels(Config::id());
}

void Adam::constructTxMsg(char* cmdStr, uint8_t adr, uint8_t reg )
{
    sprintf(cmdStr, "#%02X%1d\r", adr, reg );
}

void Adam::pollCmd(char* cmdStr)
{
    constructTxMsg(cmdStr, _devAdr(_activeChannel), _devChannel(_activeChannel) );
    
    if(false){
      g_sysMon->printf( "Adam::pollCmd _netMessasgeCount = %d\r", _netMessageCount );
    }

    if(_netMessageCount++ > (7 * Constants::numAdamChannels(Config::id())) ){
        _netMessageCount = 0;
    }else if(_netMessageCount > (5 * Constants::numAdamChannels(Config::id())) ){
      V1TempSensor::setData(V1TempSensor::Name(_activeChannel), 0, V1TempSensor::NO_CONN);
      _activeChannel = (_activeChannel + 1) % _numChannels;
    }
}

bool Adam::doCommand(int cmd, char* cmdStr, int value)
{
    switch( cmd ){
        case adComms::AD_Start:
        case adComms::AD_Stop:
        case adComms::AD_Speed:
        case adComms::AD_Vers:
        default:
            return false;
            break;
    }
    //return true;
}


bool Adam::isRunning()
{
  if (_operation != 0) {
    return (true);
  }
  return (false);
}

void Adam::resultStr(const char *str, size_t len)  // Get the ADAM response
{
  char s[mbRdRespLen] = {0};
  float tempData = 0;
  V1TempSensor::Error error = V1TempSensor::SUCCESS;
  if( len > mbRdRespLen ){
    len = mbRdRespLen;
  }
  strncpy(s, str, len);
  s[len - 1] = '\0';  //Ensure a terminating null
  if (strncmp( str + 1, "+888888", 7 ) == 0 ){
    error = V1TempSensor::NO_CONN;
  }else{
    tempData = strtof( s+1, NULL );  
    error = V1TempSensor::SUCCESS;
  }
  V1TempSensor::setData(V1TempSensor::Name(_activeChannel), tempData, error);

  _activeChannel = (_activeChannel + 1) % _numChannels;
  _netMessageCount--;
}
