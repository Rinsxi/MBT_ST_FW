// --------------------------------------------------------------------------
//  TempSensor.h
//
//  Description: temperature interface interface class
//
//  Bill Fox, 2 January 2021
//
// --------------------------------------------------------------------------
#pragma once
#include <cstddef>
#include <cstdint>
#include <atomic>

#include "systemMonitor.h"
#include "config.h"
#include "constants.h"
#include "mcp960x.h"

class TempSensor {
  public:

  static constexpr int TEMP_BANK_SIZE = 8; // Legacy constant for obsolete SPI code

  enum Error {
    SUCCESS     = 0,
    NO_CONN     = 1,
    ERROR       = 2,
  };

  // Logical names
  enum Name {
    // 8-channel board
    TC00, TEMP_TC1_0 = TC00,  // 1:0
    TC01, TEMP_TC1_1 = TC01,  // 1:1
    TC02, TEMP_TC1_2 = TC02,  // 1:2
    TC03, TEMP_TC1_3 = TC03,  // 1:3
    TC04, TEMP_TC1_4 = TC04,  // 1:4
    TC05, TEMP_TC1_5 = TC05,  // 1:5
    TC06, TEMP_TC1_6 = TC06,  // 1:6
    TC07, TEMP_TC1_7 = TC07,  // 1:7
    TC08, TEMP_TC2_0 = TC08,  // 2:0
    TC09, TEMP_TC2_1 = TC09,  // 2:1
    TC10, TEMP_TC2_2 = TC10,  // 2:2
    TC11, TEMP_TC2_3 = TC11,  // 2:3
    TC12, TEMP_TC2_4 = TC12,  // 2:4
    TC13, TEMP_TC2_5 = TC13,  // 2:5
    TC14, TEMP_TC2_6 = TC14,  // 2:6
    TC15, TEMP_TC2_7 = TC15,  // 2:7

    NumMaxTcs,
    UNKNOWN = NumMaxTcs,

    TEMP_INLET              = TC00,
    TEMP_FRONT_BEAN_PROBE   = TC01,
    TEMP_BYPASS_EXIT        = TC02,
    TEMP_HEATER_OUT         = TC03,
    TEMP_BLWR_INLT          = TC04,
    TEMP_CAT2_OUT           = TC05, // Legacy definition
    TEMP_CAT_OUT            = TEMP_CAT2_OUT,
    TEMP_DRUM_SKIN_BOTTOM   = TC06,
    Unused1                 = TC07,
    TEMP_DRUM_REAR          = TC07,
    Unused2                 = TC08,
    Unused3                 = TC09,
    Unused4                 = TC10,
    TEMP_BEAN_COOLER        = TC11,
  };

  // Required by all
  static Name TEMP_CAT_SERVO_TC;
  static Name SIZE_TEMP_ARRAY;
  static Name NUM_TEMP_INPUTS;
  static Name NUM_LOG_INPUTS;       // This is the number of TC's logged
                                    // Note it is be modified in V2TempSensor, but
                                    // is initialized to the max (stupid statics in C++)
  static const Name MAX_LOG_INPUTS
                        {Name(8)};  // 8 is the usual we will log


  // Required only for V1
  static Name TEMP_CAT1_OUT;
  static Name TEMP_DROP_ACTUATOR;

  // Getters
  virtual Name name() {return UNKNOWN;};
  virtual Error getFValue(float &tempC)         {return ERROR;};  // units = oC
  virtual Error getValueX2(uint32_t &tempX2C)   {return ERROR;};  // units = oC * 2
  virtual Error getValueX10(uint32_t &tempX10C) {return ERROR;};  // units = oC * 10
  virtual Error referenceTempC(float &tempC)    {return ERROR;};
  virtual int reg (MCP960x::Register){return 0;};
  virtual void writeExternalStatus( int const status ){};
  virtual char *busName() const {return "unset";};
  virtual char *tcName() const {return "unset";};
  virtual int idVersion( int &id, int &ver) const {return 0;};
  virtual unsigned int retryCount( bool const clearCount = false) const{return 0;};
  virtual Error selfTest( MsgType const msgType, char *errorMsgBuffer, int bufferLen )   {return ERROR;};

  virtual bool tcExists() {return true;};

  // Strings for each thermocouple
  virtual const char *tcString(){return tcStr[_name];};
  // Confidential probes, true means they shall not show in putty logs
  static bool tcConfidential(const Name name){return tcConf[name];};

  static void postStatus( Name const, MsgType const ){};

  static EventID getTcEventID( int tc) { return tcId[Name(tc)]; };

  // Desired TC order in putty log
  static constexpr Name logList(const int position){
    if( Config::pyra() )
    {
      // We only use the first six of these for Pyra
      return  0 == position ? TEMP_HEATER_OUT       :
              1 == position ? TEMP_BLWR_INLT        :
              2 == position ? TEMP_BYPASS_EXIT      :
              3 == position ? TEMP_FRONT_BEAN_PROBE :
              4 == position ? TEMP_DRUM_SKIN_BOTTOM :
              5 == position ? TEMP_BEAN_COOLER      :
              6 == position ? TEMP_INLET            :
              7 == position ? TEMP_CAT_OUT          :
              8 == position ? Unused1               :
              9 == position ? Unused2               :
             10 == position ? Unused3               :
             11 == position ? Unused4               :
             12 == position ? TEMP_TC2_4            :
             13 == position ? TEMP_TC2_5            :
             14 == position ? TEMP_TC2_6            :
             15 == position ? TEMP_TC2_7            :
             UNKNOWN;
    }
    else
    {
      return  0 == position ? TEMP_HEATER_OUT       :
              1 == position ? TEMP_CAT_OUT          :
              2 == position ? TEMP_BLWR_INLT        :
              3 == position ? TEMP_INLET            :
              4 == position ? TEMP_FRONT_BEAN_PROBE :
              5 == position ? TEMP_DRUM_SKIN_BOTTOM :
              6 == position ? TEMP_BYPASS_EXIT      :
              7 == position ? TEMP_BEAN_COOLER      :
              8 == position ? Unused1               :
              9 == position ? Unused2               :
             10 == position ? Unused3               :
             11 == position ? Unused4               :
             12 == position ? TEMP_TC2_4            :
             13 == position ? TEMP_TC2_5            :
             14 == position ? TEMP_TC2_6            :
             15 == position ? TEMP_TC2_7            :
             UNKNOWN;
    }
  };

  TempSensor(Name const name);
  ~TempSensor(){};

  protected:

    Name            _name;

    static EventID  tcId[NumMaxTcs+1];
    static char *   tcStr[NumMaxTcs+1];

  private:

    static bool     tcConf[NumMaxTcs+1];
};

