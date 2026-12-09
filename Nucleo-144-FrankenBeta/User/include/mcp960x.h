// --------------------------------------------------------------------------
//  mcp960x.h
//
//  Description: i2c thermocouple sensor
//
//  Bill Fox, 25 April 2020
//
// --------------------------------------------------------------------------

#pragma once
#include <cstddef>
#include <cstdint>
#include <atomic>
#include "i2cBus.h"
#include "nvStore.h"
#include "msgTables.h"
#include "digitalOutput.h"
#include "delayTimer.h"

class MCP960x : public Subsystem {
  public:

   enum DeviceType {
      Unidentified,
      MCP9600,
      MCP9601,
    };

    enum Register{
      STATUS          = 0x04,
      SENSOR_CONFIG   = 0x05,
      DEVICE_CONFIG   = 0x06,
      DEVICE_ID_REV   = 0x20,
    };

    enum TC_TYPE {
      TYPE_K  = 0,
      TYPE_J  = 1,
      TYPE_T  = 2,
      TYPE_N  = 3,
      TYPE_S  = 4,
      TYPE_E  = 5,
      TYPE_B  = 6,
      TYPE_R  = 7,
    };

    enum DeviceConfigRegister {
      ColdJunction0p0625C = 0 << 7,
      ColdJunction0p25C   = 1 << 7,
      ADC18bit            = 0 << 5,
      ADC16bit            = 1 << 5,
      ADC14bit            = 2 << 5,
      ADC12bit            = 3 << 5,
      Samples1            = 0 << 2,
      Samples2            = 1 << 2,
      Samples4            = 2 << 2,
      Samples8            = 3 << 2,
      Samples16           = 4 << 2,
      Samples32           = 5 << 2,
      Samples64           = 6 << 2,
      Samples128          = 7 << 2,
      NormalMode          = 0 << 0,
      ShutdownMode        = 1 << 0,
      BurstMode           = 2 << 0,
    };

    const int ColdJunctionMask  = 0x1 << 7;
    const int ADCbitsMask       = 0x3 << 5;
    const int SamplesMask       = 0x7 << 2;
    const int ModeMask          = 0x3 << 0;

    enum Status {
      Alert1        = 1 << 0,
      Alert2        = 1 << 1,
      Alert3        = 1 << 2,
      Alert4        = 1 << 3,
      OpenCircuit   = 1 << 4,
      ShortCircuit  = 1 << 5,
      ThUpdate      = 1 << 6,
      BurstComplete = 1 << 7,
    };


    MCP960x(char * const, I2CBus *const, uint16_t const i2cAddr, TC_TYPE);
    MCP960x(char * const, I2CBus *const, uint16_t const i2cAddr);
    ~MCP960x(){};

    // getters
    int idCheck(int &id);
    int idCheck(int &id, int &version);
    int type(DeviceType &deviceType)
    {
      deviceType = _deviceType;
      return Unidentified != _deviceType ? Subsystem::SS_OK : Subsystem::SS_FAIL;
    };
    int  thermocoupleTempC(float &);
    int  referenceTempC(float &);
    int  reg(Register const reg, int &data);
    Subsystem::SS_Returns selfTest( MsgType const msgType, char *errorMsgBuffer, int bufferLen );

    unsigned int retryCount( bool const clearCount );

    // setters
    int  setReg(Register const reg, uint8_t const data);

    // Convenience functions
    int tcType(TC_TYPE &type){
      int  ival   = int(type);
      int  retval = readRegBits( SENSOR_CONFIG, ival, TC_TYPE_OFFSET, TC_TYPE_MASK );
      type = TC_TYPE(ival);
      return retval;
    }
    int setTcType(TC_TYPE const type){
      return setRegBits( SENSOR_CONFIG, type, TC_TYPE_OFFSET, TC_TYPE_MASK);
    }
    int tcFilter(int &filter){
      return readRegBits( SENSOR_CONFIG, filter, TC_FILTER_OFFSET, TC_FILTER_MASK );
    }
    int setTcFilter(int const filter){
      return setRegBits( SENSOR_CONFIG, filter, TC_FILTER_OFFSET, TC_FILTER_MASK);
    }

    void setEventId(EventID eventId) {_eventId = eventId;};

    void writeExternalStatus( int const regValue ) { _externalStatusReg = regValue; };
  private:
    int         _index;

    DeviceType  _deviceType;
    int         _id;
    int         _version;
    int         _deviceConfig;
    int         _readRetries;

    I2CBus      *_bus;
    uint16_t    _addr;

    // static int const  DefaultMaxConsecutiveOcFailsV0x10  {5};

    static int const  DefaultMaxConsecutiveOcFailsV0x11  {80}; //0.25 second polling rate
    int32_t           _consecutiveOcFails       {0};
    int32_t           _maxConsecutiveOcFails    {0};

    int getMaxConsecutiveOcFails(){
      g_nvStore->read( NvStore::Int_tcConsecutiveErrors, this->_maxConsecutiveOcFails );
      if(this->_maxConsecutiveOcFails == 0){
        this->_maxConsecutiveOcFails = DefaultMaxConsecutiveOcFailsV0x11;
      }
      return this->_maxConsecutiveOcFails;
    }

    static int const  MaxConsecutiveReadFails   {10};
    int               _consecutiveReadFails     {0};

    EventID           _eventId = EventID::Invalid;

    enum PrivateRegister {
      TH_THERMOCOUPLE = 0x00,
      T_DELTA         = 0x01,
      TC_REFERENCE    = 0x02,
      ADC_RAW         = 0x03,
    };

    static const int  MCP9600_ID {0x40};
    static const int  MCP9601_ID {0x41};

    static const int  TC_TYPE_OFFSET    {4};
    static const int  TC_TYPE_MASK      {0x7 << TC_TYPE_OFFSET};
    static const int  TC_FILTER_OFFSET  {0};
    static const int  TC_FILTER_MASK    {0x7 << TC_FILTER_OFFSET};

    static const int DefaultDeviceConfig {
      // ColdJunction0p25C | ADC14bit | Samples16 | BurstMode
      ColdJunction0p25C | ADC14bit | Samples16 | NormalMode
    };

    static const int DebugLevel {1};


    int readTemp(PrivateRegister const, float &);

    int readRegBits(Register const reg, int &output, int const offset, int const mask );
    int setRegBits(Register const reg, int const input, int const offset, int const mask);
   

    std::atomic_flag  _busy;


    enum ErrorStrategyType {
      None,
      MCP960x_OC,   // use OC status flag
      Temperature,  // detect 0C to detect open
    };

    ErrorStrategyType _errorStrategy;

    DigitalOutput * const _triggerOut = {nullptr};

    DelayTimer    *_delayTimer {nullptr};

    uint32_t const  InterCmdDelay {5};  // microseconds

    int _externalStatusReg    {0};
};

