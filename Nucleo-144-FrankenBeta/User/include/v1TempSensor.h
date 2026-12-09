// ---------------------------------------------------------------------------
// tempSensor.h
//    
// Description: Manages the temperature sensor.
//
// Created: 6/15/2016
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "tempSensor.h"
//
// Note, as of 20190222, P2 is fully unsupported wrt thermocouples
//
class V1TempSensor : public TempSensor{
  public:

  /*
  */
    V1TempSensor(Name name);
    ~V1TempSensor() {};

    static void setData(Name const, float const, Error const);
    static void postStatus( Name const, MsgType const );

    // this replace the virtuals
    Name name() {return _name;};
    Error getFValue(float &);        // units = oC
    Error getValueX2(uint32_t &);   // units = oC * 2
    Error getValueX10(uint32_t &);  // units = oC * 10
    Error selfTest( MsgType const msgType, char *errorMsgBuffer = NULL, int bufferLen = 0 );

    // No poll task in v1 tempsensor, sensor polled serially
    void static inline pollTask(){return;};


  private:

    struct ThermoCouple {
      float             rawBuffer;
      Error             lastError;
      float             minTempC;
      float             maxTempC;
    };

    static struct ThermoCouple tCs[TempSensor::NumMaxTcs];
    static void runAST(Name const name);

    // components
    int   _errorCount; // used by caller!!!!
};
