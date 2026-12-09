// ---------------------------------------------------------------------------
// V1TempSensor.cpp
//
// Created: 6/15/2016
// ---------------------------------------------------------------------------

#include <stdio.h>
#include <string.h>

#include "v1TempSensor.h"
#include "errorHandler.h"
#include "systemMonitor.h"

extern ErrorHandler* g_errorHandler;



V1TempSensor::ThermoCouple    V1TempSensor::tCs[] {0};

//We want Constants:: to initialize this, but con't due it untill the first
//unit is initalized, so set it to the minimum of 1 and then it will be updated
//TempSensor::Name  TempSensor::SIZE_TEMP_ARRAY     = TempSensor::Name(1);

V1TempSensor::V1TempSensor(Name name) :
  TempSensor(name),
  _errorCount(0)
{
  if (name >= SIZE_TEMP_ARRAY) {
    g_errorHandler->registerError(ErrorHandler::INVALID_OPTION_IN_SWITCH_STMT, 
                                    __FILE__, __LINE__);
  }
  TEMP_CAT1_OUT       = Constants::cat1OnTC1_7(Config::id()) ? TEMP_TC1_7     : UNKNOWN;
  TEMP_DROP_ACTUATOR  = !Constants::cat1OnTC1_7(Config::id()) && !Constants::drumBackTC1_7(Config::id()) ? TEMP_TC1_7 : UNKNOWN;
  TEMP_CAT_SERVO_TC   = Constants::servoOnCat2(Config::id()) ? TEMP_CAT2_OUT  : TEMP_CAT1_OUT;
  SIZE_TEMP_ARRAY     = (Name)Constants::numAdamChannels(Config::id());

  switch (name ){

    case TEMP_INLET :                 tCs[int(name)].minTempC = Constants::minTempC(Config::id());   tCs[int(name)].maxTempC = Units::degFtoC(725);  break;
    case TEMP_FRONT_BEAN_PROBE:       tCs[int(name)].minTempC = Constants::minTempC(Config::id());   tCs[int(name)].maxTempC = Units::degFtoC(542);  break;
    case TEMP_HEATER_OUT:             tCs[int(name)].minTempC = Constants::minTempC(Config::id());   tCs[int(name)].maxTempC = Units::degFtoC(905);  break;
    case TEMP_BLWR_INLT:              tCs[int(name)].minTempC = Constants::minTempC(Config::id());   tCs[int(name)].maxTempC = Units::degFtoC(671);  break;
    case TEMP_CAT_OUT:                tCs[int(name)].minTempC = Constants::minTempC(Config::id());   tCs[int(name)].maxTempC = Units::degFtoC(851);  break;
    case TEMP_DRUM_SKIN_BOTTOM:       tCs[int(name)].minTempC = Constants::minTempC(Config::id());   tCs[int(name)].maxTempC = Units::degFtoC(500);  break;
    case TEMP_DRUM_REAR:              tCs[int(name)].minTempC = Constants::minTempC(Config::id());   tCs[int(name)].maxTempC = Units::degFtoC(542);  break;


    default:                          tCs[int(name)].minTempC = Constants::minTempC(Config::id());   tCs[int(name)].maxTempC = Units::degFtoC(1832); break;
  }

  tCs[name].lastError = TempSensor::SUCCESS;
  tCs[name].rawBuffer = 0.0;

};

void V1TempSensor::postStatus( Name const name, MsgType const msgType){
  g_sysMon->event(
      msgType, 
      tcId[name],
      SUCCESS != tCs[int(name)].lastError,
      0.0
      );
}



void V1TempSensor::setData(Name const name, float const tempData, Error const error)
{
  if( name <= SIZE_TEMP_ARRAY ){
#if 0
    if( error != SUCCESS ){
      g_sysMon->event(
          MsgType::AST,
          tcId[name],
          SysMonResult::Fail,
          float(error)
          );
    }else{
      if( tCs[int(name)].lastError[name] != SUCCESS ){
        // send the all clear message
        g_sysMon->event(
            MsgType::AST,
            tcId[name],
            SysMonResult::Pass,
            float(error)
            );
      }
    }
#endif
    // Remember this error
    tCs[int(name)].lastError = error;

    // Now presetn the data
    tCs[int(name)].rawBuffer = tempData;

    runAST(name);

  }
}


//---------------------------
//This is used for AST only. We can not use the selfTest(), because setData() is static and it donesn't have
//access to the this object's pointer.
//TODO, this class has too many static variables, we should move each temp and lastError
//to it's own object.
void V1TempSensor::runAST(Name const name)
{
  ThermoCouple const & tc = tCs[int(name)];
  float tempC = tc.rawBuffer;
  bool tempEvent = (tempC <= tc.minTempC) || (tempC >= tc.maxTempC ); 
  bool errorEvent =  tc.lastError != SUCCESS;
  bool fail = tempEvent || errorEvent;

  if( errorEvent )
  {
    g_sysMon->event( MsgType::AST, tcId[name], fail, tc.lastError );
  }
  else // always report temperature for tempEvent Failure or Successful test
  {
    g_sysMon->event( MsgType::AST, tcId[name], fail, Units::fDegCtoF(tempC ));
  }
}


//---------------------------
TempSensor::Error V1TempSensor::selfTest( MsgType const msgType, char *errorMsgBuffer, int bufferLen  )
{
  Error status = ERROR;

  if( g_sysMon->isEventUnused(tcId[int(_name)]) )
  {
    return SUCCESS;
  }

  if( tCs[int(_name)].lastError != SUCCESS )
  {
    status = tCs[int(_name)].lastError;
    if( bufferLen )
    {
      snprintf( errorMsgBuffer, bufferLen,"Bad conn. status=%u",status);
    }
    g_sysMon->event( MsgType::AST, tcId[_name], SysMonResult::Fail, status );
  }
  else
  {
    float tempC = tCs[int(_name)].rawBuffer;

    if ( (tempC > tCs[int(_name)].minTempC) && (tempC < tCs[int(_name)].maxTempC ) )
    {
      status = SUCCESS;
    }
    else
    {
      status = ERROR;
      if( bufferLen )
      {
        snprintf( errorMsgBuffer, bufferLen,"Bad Temp=%4.1f.",Units::fDegCtoF(tempC));
        g_sysMon->event( msgType, tcId[_name], SysMonResult::Fail, Units::fDegCtoF(tempC) );
      }
    }
  }

  return status;
}


// Returns the temperature as a float in C
TempSensor::Error
V1TempSensor::getFValue(float &temp)
{
  // Use the last valid value put in buffer, but set Error
  temp = tCs[int(_name)].rawBuffer;
  if(tCs[int(_name)].lastError){
    return tCs[int(_name)].lastError;
  }else{
    return SUCCESS;
  }
}


// API used for remote communication [units = oC * 2]
TempSensor::Error V1TempSensor::getValueX2(uint32_t &temp)
{
  float fTemp;
  Error status = this->getFValue(fTemp);
  temp = int(fTemp * 2.0 + 0.5);
  return status;
}

// API for highest resolution [units = oC * 10]
// Not possible with SPI, but SPI strategy was a disaster
TempSensor::Error V1TempSensor::getValueX10(uint32_t &temp)
{
  float fTemp;
  Error status = this->getFValue(fTemp);
  temp = int(fTemp * 10.0 + 0.5);
  return status;
}
