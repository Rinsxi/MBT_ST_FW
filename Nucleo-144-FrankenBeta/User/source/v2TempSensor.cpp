
// --------------------------------------------------------------------------
//  v2TempSensor.cpp
//
//  Description: v2 Temperature Sensors HAL, populates TempSensor class
//
//  Bill Fox, 3 January 2021
//
// --------------------------------------------------------------------------

#include "v2TempSensor.h"
#include "systemMonitor.h"

V2TempSensor::ThermoCouple 
    V2TempSensor::tCs[]       {nullptr};
int V2TempSensor::_pollIndex  {0};
int V2TempSensor::_eState     {0};

V2TempSensor::V2TempSensor(
    Name const        name,
    TcBoard *         board,
    TcBoard::Channel  channel,
    char *            nameStr
    ) :
  TempSensor::TempSensor(name)
{
  if( nameStr ){
    tCs[name].nameStr = nameStr;
  }
  else
  {
    tCs[name].nameStr = tcStr[name];
  };

  if(board)
  {
    tCs[int(name)].error   =
      (Subsystem::SS_OK == board->thermocoupleTempC(channel, tCs[int(name)].tempC)) ? SUCCESS : ERROR;

    NUM_TEMP_INPUTS = TempSensor::Name( int(NUM_TEMP_INPUTS) + 1 );

    // Determine the max index for scanning the TCs
    int possibleNum   = _name + 1;
    if( (possibleNum > SIZE_TEMP_ARRAY) && (possibleNum <= NumMaxTcs) )
    {
      SIZE_TEMP_ARRAY   = TempSensor::Name(possibleNum);
    };
  };

  tCs[int(name)].board    = board;    // Note for non-existent TCs, board will be a nullptr
                                      // We'll use this for the Poll loop and inline loops
  tCs[int(name)].channel  = channel;

  tCs[int(name)].tempC    = 25.38;  // 77.7F

  // Required for all version
  TEMP_CAT_SERVO_TC = TEMP_CAT_OUT;

  // For pyra we'll only have 6 TCs, so trim NUM_LOG_INPUTS to only
  // put what's used in the log
  if( Config::pyra() )
  {
    NUM_LOG_INPUTS = Name(6);
  }
  tCs[int(name)].minTempC = Constants::minTempC(Config::id());

  {
    float maxPreheatTempC {0.0};
    float maxRoastTempC   {0.0};
    switch (name )
    {
      case TEMP_INLET :                 maxPreheatTempC = maxRoastTempC = Units::degFtoC(1500);  break;

      case TEMP_FRONT_BEAN_PROBE:       maxPreheatTempC = Units::degFtoC(1500);
                                        maxRoastTempC   = Units::degFtoC(1500);
                                        break;

      case TEMP_HEATER_OUT:             maxPreheatTempC = maxRoastTempC = Units::degFtoC(1500);  break;
      case TEMP_BLWR_INLT:              maxPreheatTempC = maxRoastTempC = Units::degFtoC(1500);  break;
      case TEMP_DRUM_SKIN_BOTTOM:       maxPreheatTempC = maxRoastTempC = Units::degFtoC(1500);  break;
      case TEMP_BYPASS_EXIT:            maxPreheatTempC = maxRoastTempC = Units::degFtoC(1500);  break;
      case TEMP_BEAN_COOLER:            maxPreheatTempC = maxRoastTempC = Units::degFtoC(1500);  break;

                                        // It makes no sense to have a high temperature for the default
                                        // since this is never used, but if it were, this will cause
                                        // a quick error
      default:                          maxPreheatTempC = maxRoastTempC = Units::degFtoC(1500);  break;
    }
    tCs[int(name)].maxPreheatTempC  = maxPreheatTempC;
    tCs[int(name)].maxRoastTempC    = maxRoastTempC;
  }

};

void
V2TempSensor::pollTask(int const eState){

  _eState = eState;

  bool autoReset {_eState == ST_READY};
  // Read one TC each call and place results in the static
  // array
  TcBoard *board;
  // Have to find next non null board, but have to make sure
  // we don't loop for ever if none found
  for(
      int count = 0;
      count < NumMaxTcs && nullptr == tCs[_pollIndex].board;
      count++){
    _pollIndex = (_pollIndex + 1) % NumMaxTcs;
  }

  // If no boards found, nothing to do
  board = tCs[_pollIndex].board;
  if(board){  // Can't dereference unused locations....
    tCs[_pollIndex].lastError = tCs[_pollIndex].error;
    // tCs[_pollIndex].tempC = 1.0;
      tCs[_pollIndex].error = (Subsystem::SS_OK ==
        board->thermocoupleTempC(tCs[_pollIndex].channel, tCs[_pollIndex].tempC) ?
          SUCCESS :
          ERROR);

      if( tCs[_pollIndex].error == SUCCESS )
      {
        int32_t offset {0};
        g_nvStore->read( NvStore::NvReg( NvStore::Int_tcOffsetFbase + _pollIndex), offset );
        tCs[_pollIndex].tempC += Units::deltaFtoC( static_cast<int>(offset) );
      }
      // read reference temp regardless of ERROR, since the error is due
      // to tc presence, whereas referenceTempC shoud always work
      // unless chip not present or I2C hosed.
      board->referenceTempC(tCs[_pollIndex].channel, tCs[_pollIndex].refTempC);

      //g_sysMon->printf("%d,", _pollIndex );

      runAST(_pollIndex, autoReset);
  }
  _pollIndex = (_pollIndex + 1) % NumMaxTcs;
}

int
V2TempSensor::reg( MCP960x::Register reg ){
  if (tCs[int(_name)].board != nullptr) {
    return int( tCs[int(_name)].board->reg( tCs[int(_name)].channel, reg ) );
  }
  return 0;
}

void
V2TempSensor::writeExternalStatus( int const status )
{
  if (tCs[int(_name)].board != nullptr) {
    tCs[int(_name)].board->writeExternalStatus( tCs[int(_name)].channel, status );
  }
}

//---------------------------
void V2TempSensor::runAST( int index, bool autoReset)
{
  float tempC = tCs[index].tempC;
  bool errorEvent = tCs[index].error;

  bool fail = errorEvent || tcTempFail( index, tempC );

  if( errorEvent )
  {
    g_sysMon->event( MsgType::AST, tcId[index], fail, tCs[index].error );
  }
  else if(!fail && autoReset)
  {
    g_sysMon->clearEvent(tcId[index]);
  }
  else // always report temperature for tempEvent Failure
  {
    g_sysMon->event( MsgType::AST, tcId[index], fail, Units::fDegCtoF(tempC) );
  }
  
}

//---------------------------
TempSensor::Error V2TempSensor::selfTest( MsgType const msgType, char *errorMsgBuffer, int bufferLen  )
{
  Error status = ERROR;

  if( g_sysMon->isEventUnused(tcId[int(_name)]) )
  {
    return SUCCESS;
  }

  if( tCs[int(_name)].error )
  {
    status = tCs[int(_name)].error;
    snprintf( errorMsgBuffer, bufferLen,"Bad connection. status=%u",status);
    g_sysMon->event( msgType, tcId[int(_name)], SysMonResult::Fail, status );
  }
  else
  {
    float tempC = tCs[int(_name)].tempC;
    if ( tcTempFail( int(_name), tempC ) )
    {
      status = ERROR;
      snprintf( errorMsgBuffer, bufferLen,"Bad Temp=%4.1f",Units::fDegCtoF(tempC));
      g_sysMon->event( msgType, tcId[int(_name)], SysMonResult::Fail, Units::fDegCtoF(tempC) );
    }
    else
    {
      status = SUCCESS;
    }
  }

  return status;
}

bool 
V2TempSensor::tcTempFail( int const index, float const tempC )
{
  return
    ( (tempC < tCs[index].minTempC) ||
      ST_ROAST == _eState ? (tempC > tCs[index].maxRoastTempC)
                          : (tempC > tCs[index].maxPreheatTempC)
    );
}

TempSensor::Error
V2TempSensor::getFValue(float &tempC){
  tempC = tCs[int(_name)].tempC;
  return tCs[int(_name)].error;
}

TempSensor::Error
V2TempSensor::getValueX2(uint32_t &tempX2C){
  tempX2C = int(2.0 * tCs[int(_name)].tempC);
  return tCs[int(_name)].error;
}

TempSensor::Error
V2TempSensor::getValueX10(uint32_t &tempX10C){
  tempX10C = int(10.0 * tCs[int(_name)].tempC);
  return tCs[int(_name)].error;
}

TempSensor::Error
V2TempSensor::referenceTempC(float &tempC){
  tempC = tCs[int(_name)].refTempC;
  return tCs[int(_name)].error;
}

// eof
