
// ---------------------------------------------------------------------------
// ticStepper.h
//
// Description: Pololu Tic stepper controller, header
//
// Created: 2021-05-18
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>

#include "subsystem.h"
#include "i2cBus.h"
#include "systemMonitor.h"
#include "digitalOutput.h"
#include "delayTimer.h"

class TicStepper : public Subsystem {

  public:

    enum ReturnCode {
      Success,
      Disabled,
      BadParameter,
      Fail,
    };

    enum LogLevel {
      None,
      I2Cfails,
    };

    static const LogLevel _logLevel {I2Cfails};
    //-------------------------------------
    // Quick commands (no data)

    enum Quick {
      HaltAndHold           = 0x89,
      ResetCommandTimeout   = 0x8c,
      DeEnergize            = 0x86,
      Energize              = 0x85,
      ExitSafeStart         = 0x83,
      EnterSafeStart        = 0x8f,
      Reset                 = 0xb0,
      ClearDriverError      = 0x8a,
    };

    ReturnCode quick(Quick const cmd);

    //-------------------------------------
    // 7-bit write commands

    enum CommandsWr7 {
      SetCurrentLimit       = 0x91,
      SetDecayMode          = 0x92,
      SetStepMode           = 0x94,
      GoHome                = 0x97,
      SetAGCOption          = 0x98,
    };

    ReturnCode writeReg7( CommandsWr7 const cmd, uint8_t const data ){
      if( Subsystem::SS_OK == _bus->write( _addr, uint8_t(cmd), data ) ){
        return Success;
      }else{
        logMsg( "writeReg7", int(cmd) );
        return Fail;
      }
    }

    //-------------------------------------
    // 32-bit write commands

    enum CommandsWr32 {
      SetTargetPosition     = 0xe0,
      SetTargetVelocity     = 0xe3,
      HaltAndSetPosition    = 0xec,
      SetMaxSpeed           = 0xe6,
      SetStartingSpeed      = 0xe5,
      SetMaxAcceleration    = 0xea,
      SetMaxDeceleration    = 0xe9,
    };

    // Use CommandsWr32 command above to write 32 bit registers
    ReturnCode writeReg32( CommandsWr32 const, int32_t const );

    //-------------------------------------
    // Block Read
    //
    enum VariableOffsets {
      OperationState8       = 0x00,
      ErrorStatus16         = 0x02,
      PlanningMode8         = 0x09,
      MotorTargetPosition32 = 0x0a,
      MaxSpeed32            = 0x16,
      MaxDeceleration32     = 0x1a,
      MaxAcceleration32     = 0x1e,
      CurrentPosition32     = 0x22,
      DeviceReset8          = 0x32,
      StepMode8             = 0x49,
      CurrentLimit8         = 0x4a,
    };
  private:
    enum CommandsBlockRead {
      GetVariable           = 0xa1,
      GetVariableClearErr   = 0xa2,
      GetSettingCmd         = 0xa8,
    };
  public:

    ReturnCode getVariable( int const offset, int32_t &result, int const length )
    {
      return blockRead( GetVariable, offset, result, length );
    }
    ReturnCode getVariableClearError( int const offset, int32_t &result, int const length )
    {
      return blockRead( GetVariableClearErr, offset, result, length );
    }

    void init();
    void deInit();
    void reset();
    void powerEnable( bool const );
    void showRegisters();

    // Getters

    int32_t microStepsPerStep(){ return MicroPerStep; };
    int32_t stepsPerRev()       { return StepsPerRev; };

    TicStepper(char * const, I2CBus *const, uint16_t const i2cAddr, DigitalOutput * const reset, DigitalOutput * const power);
    ~TicStepper(){};

  protected:

  private:

    // Provision "Op"erational Settings
    const bool UnitTestSettings  {true};  // not in use....

    const bool LogSets           {false};
#if 0
      // These are NOT the values we want, used only for unit testing
      // Just make sure these are all valid settings different from desired
      float const   OpCurrentLimit_mA  {1750.0};   // mA
      int const     OpMaxSpeed         {10100000}; // microsteps per 10,000s
      int const     OpMaxAcceleration  {101000};   // microsteps per 100s**2
      uint8_t const OpStepMode         {5};        // 1/64 step
#endif

#if 1
      // These are the setting we want and will be used, set at each init()
      float const   OpCurrentLimit_mA  {1500.0};   // mA
      int const     OpMaxSpeed         {10000000}; // microsteps per 10,000s
      int const     OpMaxAcceleration  {100000};   // microsteps per 100s**2
      uint8_t const OpStepMode         {7};        // 1/64 step
#endif

    I2CBus        *_bus;
    uint16_t      _addr;
    DigitalOutput *_reset;
    DigitalOutput *_power;

    DelayTimer    *_timer;
    DigitalOutput *_testSync;

    ReturnCode blockRead( CommandsBlockRead const cmd, int const offset, int32_t &result, int const length );
    void bytesToInt32( int32_t &result, uint8_t *buffer, int const length );
    void int32ToBytes( uint8_t *buffer, int32_t const dword, int const length );
    void setRegisters();

    void testSyncPulse();

    static int const MaxI2cPayload  {4};

    int const MicroPerStep          {64};
    int const StepsPerRev           {200};

    static float const CurrentLimit_mAperUnit;


    void logMsg( char * const cmdName, int const cmd );


    static constexpr int clCodeFromCurrent( float const currentmA ){
      return int(currentmA / CurrentLimit_mAperUnit + 0.5);
    };

    static constexpr float cl_mAfromCode( int const code ){
      return float(code) * CurrentLimit_mAperUnit;
    };


};
