// --------------------------------------------------------------------------
//  v2TempSensor.h
//
//  Description: v2 Temperature Sensors HAL, populates TempSensor class, header
//
//  Bill Fox, 3 January 2021
//
// --------------------------------------------------------------------------
#pragma once
#include <cstddef>
#include <cstdint>
#include <atomic>

#include "tempSensor.h"
#include "tcBoard.h"
#include "nvStore.h"

// V2 Temperature sensors
//
// The TCs are connected to multiple thermocouple boards, each supporting
// six sensors. Kiosk class creates an array of TempSensors binding
// each sensor to a specific board and channel (connector), identified
// uniquely by the Name enum defined in the TempSensor class
// A static poolTask() cycles through and reads each board, channel, one
// per cycle and stores the results in the static array
// The three functions that get the temperature use only the values saved
// in the cache array, tCs[], no access occurs
// This architecture keeps a deterministic timing for the reads of the
// thermocouples no many how many times the system "reads" a value. This
// maintains a fixed sample rate for the sampled data processing.
//
// Present hardware has two TC boards, instantiation is in Kiosk

class V2TempSensor : public TempSensor {

#include "eStates.inc"

  public:

    Name name() {return _name;};
    Error getFValue(float &tempC);          // units = oC
    Error getValueX2(uint32_t &tempX2C);    // units = oC * 2
    Error getValueX10(uint32_t &tempX10C);  // units = oC * 10
    Error selfTest(MsgType const msgType, char *errorMsgBuffer, int bufferLen );

    Error referenceTempC(float &tempC);

    int reg( MCP960x::Register reg );
    void writeExternalStatus( int const status );
    char * busName () const {
      return (tCs[int(_name)].board != nullptr) ? tCs[int(_name)].board->busName() : (char*)"<null>";
    };
    char * tcName() const
    {
      return (tCs[int(_name)].board != nullptr) ? tCs[int(_name)].board->tcName(tCs[int(_name)].channel) : (char*)"<null>";
    };

    int idVersion( int &id, int &version) const
    {
      if (tCs[int(_name)].board == nullptr) {
        id = 0;
        version = 0;
        return -1;
      }
      return tCs[int(_name)].board->idVer( tCs[int(_name)].channel, id, version );
    };

    unsigned int retryCount( bool const clearCount = false) const
    {
      return (tCs[int(_name)].board != nullptr) ? tCs[int(_name)].board->retryCount(tCs[int(_name)].channel, clearCount) : 0;
    };

    V2TempSensor(Name const, TcBoard *, TcBoard::Channel, char * nameStr = nullptr );
    ~V2TempSensor();

    void static runAST( int index, bool autoReset );

    bool tcExists(){ return tCs[int(_name)].board != nullptr; };
    const char *tcString()
    {
      return 
        tCs[_name].nameStr
        ? tCs[_name].nameStr
        : tcStr[_name]
        ;
    };

    // grab the eState definitions for state based temperature errors
    void static pollTask(int const eState);

  private:


    // Static array of all data gathered by polling for retrieving by
    // call to each object
    struct ThermoCouple {
      TcBoard           *board;
      TcBoard::Channel  channel;
      float             tempC, refTempC;
      Error             error, lastError;
      float             minTempC;
      float             maxPreheatTempC;  // Note Preheat is the default temp any time
                                          // except not in Roast
      float             maxRoastTempC;    // Only during the roast state assuming that
                                          // the bean cooler temp is always higher
      float             maxTempC;
      char *            nameStr;
    };


    // static items, one available to all objects
    //
    static struct ThermoCouple tCs[NumMaxTcs];
    static int    _pollIndex;
    static int    _eState;

    static bool   tcTempFail( int const index, float const tempc );

};
