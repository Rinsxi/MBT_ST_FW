// --------------------------------------------------------------------------
//  mcp960x.cpp
//
//  Description: i2c thermocouple sensor
//
//  Bill Fox, 24 April 2020
//
// --------------------------------------------------------------------------

#include "mcp960x.h"
#include "systemMonitor.h"
#include "units.h"

MCP960x::MCP960x( char * const nameString, I2CBus *const bus, uint16_t const i2cAddr, TC_TYPE typeOfTc) :
  Subsystem::Subsystem(nameString),
  _deviceType(Unidentified),
  _bus(bus),
  _addr(i2cAddr),
  _deviceConfig(DefaultDeviceConfig),
  _consecutiveOcFails(0),
  _consecutiveReadFails(0),
  _readRetries(0),
  _errorStrategy(None),
  _busy(ATOMIC_FLAG_INIT),
  //_triggerOut(new DigitalOutput( GPIO::PC9 )),
  _triggerOut(nullptr),
  _delayTimer(new DelayTimer())
{
  // Have to enable to query the device
  this->ssPresent(true);
  this->ssEnable(true);
  int id, version;
  int idResult = Subsystem::SS_FAIL;
  // A flash reset can catch I2C1 mid-byte. Retry before latching the chip off.
  int const idCheckTries = 5;
  uint32_t const idRetryDelay_ms = 20;
  for( int attempt = 0; attempt < idCheckTries; attempt++ )
  {
    this->_bus->releaseBus();
    idResult = this->idCheck(id, version);
    // A short first read can turn 0x41 into 0x40. One 0x40 is read again.
    // Two in a row is an MCP9600, and the disable below still applies.
    if( Subsystem::SS_OK == idResult && MCP9600_ID == id )
    {
      if( nullptr != g_sysMon )
      {
        g_sysMon->printf( "%s ID 0x40, reading again\r", this->ssName() );
      }
      this->_delayTimer->delay_ms( idRetryDelay_ms );
      this->_bus->releaseBus();
      idResult = this->idCheck(id, version);
    }
    if( Subsystem::SS_OK == idResult )
    {
      if( attempt > 0 && MCP9600_ID != id && nullptr != g_sysMon )
      {
        g_sysMon->printf( "%s ID read recovered on try %d\r", this->ssName(), attempt + 1 );
      }
      break;
    }
    if( (attempt + 1) < idCheckTries )
    {
      this->_delayTimer->delay_ms( idRetryDelay_ms );
    }
  }
  if( Subsystem::SS_OK == idResult ){
    _id       = id;
    _version  = version;
    if( 0x40 == _id ){
      // Can't use the MCP9600
      this->ssEnable(false);
    }else{
      this->setTcType(typeOfTc);
      this->setTcFilter( 4 );
      this->setReg( DEVICE_CONFIG, _deviceConfig );

      g_nvStore->read( NvStore::Int_tcConsecutiveErrors, this->_maxConsecutiveOcFails );

      switch (_version){
        case 0x11:
        default:
          _errorStrategy = MCP960x_OC;
          // logic replaced with getMaxConsecutiveOcFails() fn
          //
          // if( 0 == this->_maxConsecutiveOcFails ){
          //   this->_maxConsecutiveOcFails = DefaultMaxConsecutiveOcFailsV0x11;
          // }
          break;
      }
    }
  }else{
    this->ssEnable(false);
    if( nullptr != g_sysMon )
    {
      g_sysMon->printf( "%s ID read failed, sensor disabled\r", this->ssName() );
    }
  }
};

MCP960x::MCP960x( char * const nameString, I2CBus * const bus, uint16_t const i2cAddr) :
  MCP960x::MCP960x( nameString, bus, i2cAddr, TYPE_K )
{}

int
MCP960x::idCheck(int &id ){
  int ver;
  return idCheck( id, ver );
}

int
MCP960x::idCheck(int &id, int &version){
  int     retVal;
  uint8_t result[2] {0};


  retVal = _bus->read( _addr, DEVICE_ID_REV, result, 2 );
  if( Subsystem::SS_OK != retVal ){
    return retVal;
  }
  id      = int(result[0]);
  version = int(result[1]);
  switch(id){
    case MCP9600_ID:
      _deviceType = MCP9600;
      break;
    case MCP9601_ID:
      _deviceType = MCP9601;
      break;
    default:
      _deviceType = Unidentified;
  };
  return Unidentified != _deviceType ? Subsystem::SS_OK : Subsystem::SS_FAIL;
}

int
MCP960x::readRegBits(Register const reg, int &output, int const offset, int const mask ){

  if( not this->ssEnable() ){ return Subsystem::SS_NOT_AVAIL; }

  int rval;
  uint8_t result = 0;
  rval = _bus->read( _addr, reg, &result );
  if(Subsystem::SS_OK == rval){
    result = TC_TYPE( (result & mask) >> offset );
    output = int(result);
  }
  return rval;
}


int
MCP960x::setRegBits(Register const reg, int const input, int const offset, int const mask){
  if( not this->ssEnable() ){ return Subsystem::SS_NOT_AVAIL; }

  int rval;
  uint8_t regValue;
  while(_busy.test_and_set()) {}
  rval = _bus->read( _addr, SENSOR_CONFIG, &regValue );
  if(Subsystem::SS_OK != rval){
    return rval;
  }
  regValue &= ~mask;
  regValue |= (input << offset) & mask;
  rval = _bus->write( _addr, reg, regValue );
  _busy.clear();
  return rval;
}

int
MCP960x::reg( Register const reg, int &data ){
  if( not this->ssEnable() ){ return Subsystem::SS_NOT_AVAIL; }

  int rval;
  uint8_t regVal = 0;

  rval = _bus->read( _addr, uint8_t(reg), &regVal );
  data = int(regVal);

  return rval;
}

int
MCP960x::setReg( Register const reg, uint8_t const data ){
  return _bus->write( _addr, uint8_t(reg), data );
}

int
MCP960x::referenceTempC(float &tempC){
  tempC = 0.0;
  return readTemp( TC_REFERENCE, tempC );
}
int
MCP960x::thermocoupleTempC(float &tempC){
  if( not this->ssEnable() ){ return Subsystem::SS_NOT_AVAIL; }

  int retval = Subsystem::SS_OK;

  // tempC = 0.0;
  if( readTemp( TH_THERMOCOUPLE, tempC ) != Subsystem::SS_OK )
  {
    if( _consecutiveReadFails >= MaxConsecutiveReadFails )
    {
      retval = Subsystem::SS_NOT_AVAIL;
      if( MaxConsecutiveReadFails == _consecutiveReadFails )
      {
        g_sysMon->printf("%s failed read\r", ssName() );
      };
    }
    else
    {
      _consecutiveReadFails = 0;
    }
  };

  // uint8_t writeData = 0;
  // this->setReg( STATUS, writeData );
  // this->setReg( DEVICE_CONFIG, (_deviceConfig & ~ModeMask) | ShutdownMode );

  // _delayTimer->delay_us( InterCmdDelay );

  switch( _errorStrategy ){
    case None:
    default:
      break;

    case MCP960x_OC:

      int statusRegister;
      statusRegister = 0;
      this->reg( STATUS, statusRegister );
      this->writeExternalStatus(statusRegister);
      // Use the injected status, don't read it here
      // statusRegister = _externalStatusReg;

      if( OpenCircuit & statusRegister ){
        _consecutiveOcFails++;
        if( false )
        {
          g_sysMon->printf("%s: OpenCircuit SR = 0x%02x\r", ssName(), statusRegister );
        }

        if(_triggerOut)
        {
          _triggerOut->enable();
        };

        int maxConsecutiveOcFails = this->getMaxConsecutiveOcFails();
        if( _consecutiveOcFails >= this->_maxConsecutiveOcFails ){
          retval = Subsystem::SS_NOT_AVAIL;
          if( maxConsecutiveOcFails == _consecutiveOcFails )
          {
            g_sysMon->printf("%s failed open\r", ssName() );
          };
          {
          }
        }
      }else{
        _consecutiveOcFails = 0;

        if(_triggerOut)
        {
          _triggerOut->disable();
        };

      };
      break;

    case Temperature:
      if( tempC < 20.0 ){
        retval = Subsystem::SS_NOT_AVAIL;
      }
      break;
  }

  // this->setReg( DEVICE_CONFIG, _deviceConfig );

  return int(retval);
}

//------------------------------
//This is called from POST or BIST
Subsystem::SS_Returns MCP960x::selfTest( MsgType const msgType, char *errorMsgBuffer, int bufferLen  )
{
  float tempC = 0.0;
  Subsystem::SS_Returns status = Subsystem::SS_FAIL;

  if( not ssEnable() )
  {
    snprintf(errorMsgBuffer, bufferLen,"%s:SubSys not enabled", ssName());
    return Subsystem::SS_FAIL;
  }

  status = (Subsystem::SS_Returns)readTemp( TH_THERMOCOUPLE, tempC );

  return status;
}



// private
int
MCP960x::readTemp( PrivateRegister const reg, float &tempC ){
  if( not this->ssEnable() ){ return Subsystem::SS_NOT_AVAIL; }

  if(TH_THERMOCOUPLE != reg && TC_REFERENCE != reg){
    return -200;
  }

  int       rval[3];
  uint16_t  bufs[3];

  uint8_t   buffer[2] {0};

  int       select    {-1};
  
  rval[0] = _bus->read( _addr, reg, buffer, 2 ); bufs[0] = Units::packArrayHL( buffer );
  select = 0;

  // buffer[0] = buffer[1] = 0;
  // rval[1] = _bus->read( _addr, reg, buffer, 2 ); bufs[1] = Units::packArrayHL( buffer );
  //
  // if( bufs[0] == bufs[1] ) {
  //   select = 0;
  // }else{
  //   buffer[0] = buffer[1] = 0;
  //   rval[2] = _bus->read( _addr, reg, buffer, 2 ); bufs[2] = Units::packArrayHL( buffer );
  //   if( bufs[1] == bufs[2] ){
  //     select = 1;
  //     _readRetries += 1;
  //     if( DebugLevel >= 2 ){ g_sysMon->printf("!"); };
  //   }else if( bufs[2] == bufs[0] ){
  //     select = 2;
  //     _readRetries += 2;
  //     if( DebugLevel >= 2 ){ g_sysMon->printf("$"); };
  //   }else{
  //     _readRetries += 3;
  //     if( DebugLevel >= 1 ){ g_sysMon->printf("*"); };
  //   }
  // }

  if( (select >= 0) && Subsystem::SS_OK == rval[select] ){
    tempC = float( bufs[select] ) / 16.0;
    return rval[select];
  }
  return Subsystem::SS_NOT_AVAIL;
}

unsigned int 
MCP960x::retryCount( bool const clearCount ){
  unsigned int retries = _readRetries;
  if( clearCount ){
    _readRetries = 0;
  }
  return retries;
}
