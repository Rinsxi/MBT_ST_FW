// ---------------------------------------------------------------------------
// ticStepper.cpp
//
// Description: Pololu Tic stepper controller
//
// Created: 2021-05-18
// ---------------------------------------------------------------------------

#include "ticStepper.h"

/*
 * Tic Stepper constructor
 */
TicStepper::TicStepper(
    char * const nameStr,
    I2CBus * i2cBus,
    uint16_t const i2cAddr,
    DigitalOutput * reset,
    DigitalOutput * power
      ) :
  Subsystem::Subsystem(nameStr),
  _bus(i2cBus),
  _addr(i2cAddr),
  _reset(reset),
  _power(power)
{
  this->ssPresent(true);
  _testSync  = new DigitalOutput( DigitalOutput::TEST_SYNC ); // active hi, initially deasserted
  _testSync->off();
}

float const TicStepper::CurrentLimit_mAperUnit {71.615};

void
TicStepper::init(){

  do{
    ssEnable(true);

    g_sysMon->printf("%s: Initializing\r", ssName() );

    if( quick( Reset ) != Success ){
      g_sysMon->printf("%s: Reset I2C failure\r", ssName() );
      break;
    }

    // Provision the stepper
    setRegisters();

    if( writeReg32( HaltAndSetPosition, 0 ) != Success){
      g_sysMon->printf("%s: HaltAndSetPosition I2C failure\r", ssName() );
      break;
    }

    if( quick( ExitSafeStart ) != Success ){
      g_sysMon->printf("%s: ExitSafeStart I2C failure\r", ssName() );
      break;
    }

    showRegisters();

  }while(false);
}

void
TicStepper::deInit()
{
  ssEnable(false);
}

TicStepper::ReturnCode
TicStepper::quick( Quick const cmd ){

  if( not ssEnable() ){
    return Disabled;
  }

  if( Subsystem::SS_OK != _bus->write( _addr, uint8_t(cmd) ) ){
    if(_logLevel > None){
      logMsg( "quick", int(cmd) );
    }
    return Fail;
  }
  return Success;
}

void
TicStepper::reset()
{
  _reset->enable();
  _timer->delay_us( 250 );
  _reset->disable();
}

void
TicStepper::powerEnable( bool const enable )
{
  _power->state( enable );
}
// Private functions
//
TicStepper::ReturnCode
TicStepper::blockRead( CommandsBlockRead const cmd, int const offset, int32_t &result, int const length ){


  if( not ssEnable() ){
    return Disabled;
  }

  int ssReturn;
  unsigned char buffer[MaxI2cPayload] {0};

  if( length > MaxI2cPayload ){
    return BadParameter;
  }

  ssReturn = _bus->read( _addr, cmd, offset, buffer, length );

  if(Subsystem::SS_OK != ssReturn){
    if(_logLevel > None){
      testSyncPulse();
      logMsg( "blockRead", int(cmd) );
    }
    return Fail;
  }

  bytesToInt32( result, buffer, length );

  return Success;
}

void
TicStepper::bytesToInt32( int32_t &result, uint8_t *buffer, int const length )
{
  result = 0;

  for( int i = length; i > 0; i-- ){
    result = result << 8;
    result |= buffer[i-1];
  }
}

void
TicStepper::int32ToBytes( uint8_t *buffer, int32_t const dword, int const length )
{
  int32_t dwordCopy = dword;
  for( int i = 0; i < length; i++ ){
    buffer[i] = dwordCopy & 0xff;
    dwordCopy = dwordCopy >> 8;
  }
}

TicStepper::ReturnCode
TicStepper::writeReg32( CommandsWr32 const cmd, int32_t const dword )
{

  if( not ssEnable() ){
    return Disabled;
  }

  uint8_t buffer[4] {0};
  int32ToBytes( buffer, dword, 4 );
  if( Subsystem::SS_OK != _bus->write(_addr, uint8_t(cmd), buffer, 4) ){
    if(_logLevel > None){
      testSyncPulse();
      logMsg( "writeReg32", int(cmd) );
    }

    return Fail;
  }
  return Success;
}

void
TicStepper::logMsg( char * const cmdName, int const cmd ){
  g_sysMon->printf("%s: %s(0x%02x...) failure\r", ssName(), cmdName, cmd);
}

void
TicStepper::setRegisters()
{

  if( not ssEnable() ){
    return;
  }

  // Provision the stepper

  // Disable command timeout
  // Note: There is no way to do this from I2C interface

  // Set the current limit
  uint8_t setCode = clCodeFromCurrent( OpCurrentLimit_mA );
  if( LogSets ){
    g_sysMon->printf( "%s: Set current limit to %3.0fmA(%d)\r", ssName(), OpCurrentLimit_mA, int(setCode) );
  }
  writeReg7( SetCurrentLimit, setCode );

  // Set the max speed
  if( LogSets ){
    g_sysMon->printf( "%s: Set MaxSpeed to %d microsteps per 10,000s\r", ssName(), OpMaxSpeed );
  }
  writeReg32( SetMaxSpeed, OpMaxSpeed );

  // Set the max accleration
  if( LogSets ){
    g_sysMon->printf( "%s: Set MaxAcceleration to %d microsteps per 100s**2\r", ssName(), OpMaxAcceleration );
  }
  writeReg32( SetMaxAcceleration, OpMaxAcceleration );

  // Set step mode
  if( LogSets ){
    g_sysMon->printf( "%s: Set Step Mode to %d\r", ssName(), OpStepMode );
  }
  writeReg7( SetStepMode, OpStepMode );

}

void
TicStepper::showRegisters(){

  if( not ssEnable() ){
    return;
  }

  int32_t data {0};

  // reading command timeout does not work from I2C

  getVariable( CurrentLimit8, data, 1 );
  g_sysMon->printf( "%s: current limit %dmA(%d)\r", ssName(), int(cl_mAfromCode(data)), data );

  getVariable( MaxSpeed32, data, 4 );
  g_sysMon->printf( "%s: max speed %d microsteps per 10,000s\r", ssName(), data );

  getVariable( MaxAcceleration32, data, 4 );
  g_sysMon->printf( "%s: max acceleration %d microsteps per 100s**2\r", ssName(), data );

  getVariable( StepMode8, data, 1 );
  g_sysMon->printf( "%s: step mode %d\r", ssName(), data );
}


void
TicStepper::testSyncPulse(){
  _testSync->on();
  _timer->delay_us( 5 );
  _testSync->off();
}
