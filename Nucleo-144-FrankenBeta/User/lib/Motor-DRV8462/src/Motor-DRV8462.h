/** Motor-DRV8462.h
//
// Motor-DRC8462 uses code and structure from the drv8434s-arduino library 
// (https://github.com/pololu/drv8434s-arduino Copyright (c) 2022-2023 Pololu Corporation (www.pololu.com)) which is licensed under the MIT License.
// 
//  
//   Motor-DRC8462 is licensed under the MIT License. See the LICENSE file for details.
//   
//   @author Pierre V. Baudin
//   @date 09-25-2023
*/


#ifndef MOTOR_DRV8462_H
#define MOTOR_DRV8462_H

#include <cstdint>
#include "stm32f4xx_hal.h"
#include "TI-SPI-Chip.h"
#include "FlexyStepper.h"
// #include "stm32f4xx_hal_spi.h"


// Register addresses
enum class DRV8462RegAddr : uint8_t
{
    FAULT        = 0x00,
    DIAG1        = 0x01,
    DIAG2        = 0x02,
    DIAG3        = 0x03,

    CTRL1        = 0x04,
    CTRL2        = 0x05,
    CTRL3        = 0x06,
    CTRL4        = 0x07,
    CTRL5        = 0x08,
    CTRL6        = 0x09,
    CTRL7        = 0x0A,
    CTRL8        = 0x0B,
    CTRL9        = 0x0C,
    CTRL10       = 0x0D,
    CTRL11       = 0x0E,
    CTRL12       = 0x0F,
    CTRL13       = 0x10,
    // CTRL14 defined at bottom because of its address

    INDEX1       = 0x11,
    INDEX2       = 0x12,
    INDEX3       = 0x13,
    INDEX4       = 0x14,
    INDEX5       = 0x15,

    CUSTOM_CTRL1 = 0x16,
    CUSTOM_CTRL2 = 0x17,
    CUSTOM_CTRL3 = 0x18,
    CUSTOM_CTRL4 = 0x19,
    CUSTOM_CTRL5 = 0x1A,
    CUSTOM_CTRL6 = 0x1B,
    CUSTOM_CTRL7 = 0x1C,
    CUSTOM_CTRL8 = 0x1D,
    CUSTOM_CTRL9 = 0x1E,

    ATQ_CTRL1    = 0x1F,
    ATQ_CTRL2    = 0x20,
    ATQ_CTRL3    = 0x21,
    ATQ_CTRL4    = 0x22,
    ATQ_CTRL5    = 0x23,
    ATQ_CTRL6    = 0x24,
    ATQ_CTRL7    = 0x25,
    ATQ_CTRL8    = 0x26,
    ATQ_CTRL9    = 0x27,
    ATQ_CTRL10   = 0x28,
    ATQ_CTRL11   = 0x29,
    ATQ_CTRL12   = 0x2A,
    ATQ_CTRL13   = 0x2B,
    ATQ_CTRL14   = 0x2C,
    ATQ_CTRL15   = 0x2D,
    ATQ_CTRL16   = 0x2E,
    ATQ_CTRL17   = 0x2F,
    ATQ_CTRL18   = 0x30,

    SS_CTRL1     = 0x31,
    SS_CTRL2     = 0x32,
    SS_CTRL3     = 0x33,
    SS_CTRL4     = 0x34,
    SS_CTRL5     = 0x35,

    CTRL14       = 0x36,
};


class DRV8462SPI : public TI_SPI_Chip {
public:
  uint8_t readReg(DRV8462RegAddr address){ return TI_SPI_Chip::readReg((uint8_t)address); };
  uint8_t writeReg(DRV8462RegAddr address, uint8_t value) { return TI_SPI_Chip::writeReg((uint8_t)address, value); };

  void configurePins() override;
  void setSpiPhaseAndPol() override;
};


/// Bits that are set in the return value of readFault() to indicate warning and
/// fault conditions.
///
/// See the DRV8462 datasheet for detailed descriptions of these conditions.
enum class DRV8462FaultBit : uint8_t
{
  /// Fault indication (0 when nFAULT pin is high, 1 when nFAULT pin is low)
  FAULT = 7,
  /// SPI protocol error (latched)
  SPI_ERROR = 6,
  /// Supply undervoltage lockout fault
  UVLO = 5,
  /// Charge pump undervoltage fault
  CPUV = 4,
  /// Overcurrent fault
  OCP = 3,
  /// Motor stall
  STL = 2,
  /// Overtemperature warning or shutdown
  TF = 1,
  /// Open load
  OL = 0,
};

/// Bits that are set in the return value of readDiag1() to indicate warning and
/// fault conditions.
///
/// See the DRV8462 datasheet for detailed descriptions of these conditions.
enum class DRV8462Diag1Bit : uint8_t
{
  /// Overcurrent fault on low-side FET of half bridge 2 in BOUT
  OCP_LS2_B = 7,
  /// Overcurrent fault on high-side FET of half bridge 2 in BOUT
  OCP_HS2_B = 6,
  /// Overcurrent fault on low-side FET of half bridge 1 in BOUT
  OCP_LS1_B = 5,
  /// Overcurrent fault on high-side FET of half bridge 1 in BOUT
  OCP_HS1_B = 4,
  /// Overcurrent fault on low-side FET of half bridge 2 in AOUT
  OCP_LS2_A = 3,
  /// Overcurrent fault on high-side FET of half bridge 2 in AOUT
  OCP_HS2_A = 2,
  /// Overcurrent fault on low-side FET of half bridge 1 in AOUT
  OCP_LS1_A = 1,
  /// Overcurrent fault on high-side FET of half bridge 1 in AOUT
  OCP_HS1_A = 0,
};


/// Bits that are set in the return value of readDiag2() to indicate warning and
/// fault conditions.
///
/// See the DRV8462 datasheet for detailed descriptions of these conditions.
enum class DRV8462Diag2Bit : uint8_t
{
  /// device operating with standstill power saving mode.
  STSL = 7,
  /// Overtemperature warning
  OTW = 6,
  /// Overtemperature shutdown
  OTS = 5,
  /// Stall detection learning successful
  STL_LRN_OK = 4,
  /// Motor stall condition
  STALL = 3,
  /// auto torque learning successful
  LRN_DONE = 2,
  /// Open load on BOUT
  OL_B = 1,
  /// Open load on AOUT
  OL_A = 0,
};

// won't implement DIAG3 unless it becomes needed later

/// Possible arguments to setDecayMode().
enum class DRV8462DecayMode : uint8_t
{
  Slow                   = 0b000,
  Mixed30                = 0b100,
  Mixed60                = 0b101,
  SmartTuneDynamicDecay  = 0b110,
  SmartTuneRippleControl = 0b111,

  // These are not supported by the DRV8462.
  // IncSlowDecMixed30      = 0b001,
  // IncSlowDecMixed60      = 0b010,
  // IncSlowDecFast         = 0b011,
};

/// Possible arguments to setStepMode().
enum class DRV8462StepMode : uint8_t
{
  /// Full step with 100% current
  FullStep = 0b0000,

  /// Full step with 71% current
  MicroStep1     = 0b0001,

  /// Non-circular 1/2 step
  MicroStep2_NC  = 0b0010,

  /// Circular 1/2 step
  MicroStep2     = 0b0011,

  MicroStep4     = 0b0100,
  MicroStep8     = 0b0101,
  MicroStep16    = 0b0110,
  MicroStep32    = 0b0111,
  MicroStep64    = 0b1000,
  MicroStep128   = 0b1001,
  MicroStep256   = 0b1010,
};

static constexpr int stepModeDivisor(DRV8462StepMode mode)
{
  switch(mode)
  {
    case DRV8462StepMode::FullStep:      return 1;
    case DRV8462StepMode::MicroStep1:    return 1;
    case DRV8462StepMode::MicroStep2_NC: return 2;
    case DRV8462StepMode::MicroStep2:    return 2;
    case DRV8462StepMode::MicroStep4:    return 4;
    case DRV8462StepMode::MicroStep8:    return 8;
    case DRV8462StepMode::MicroStep16:   return 16;
    case DRV8462StepMode::MicroStep32:   return 32;
    case DRV8462StepMode::MicroStep64:   return 64;
    case DRV8462StepMode::MicroStep128:  return 128;
    case DRV8462StepMode::MicroStep256:  return 256;
    default:                             return 1;
  }
}

/// This class provides high-level functions for controlling a DRV8462 stepper
/// motor driver.
class DRV8462_StepperDriver : public FlexyStepper
{
public:
  /// The default constructor.
  DRV8462_StepperDriver(    
          //SPI_port is SPI1, SPI2, SPI3, etc. not a full spi handle object
          //this constructor creates the spi handle object
          SPI_TypeDef  *SPI_Port, 
          GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
          GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
          GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
          GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
          GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin,
          GPIO_TypeDef *step_GPIO_Port, uint16_t step_Pin);
  // alternate constructor that lets you use a pin list struct
  DRV8462_StepperDriver(SPI_TypeDef *SPI_Port, DRV8462SPI::TI_SPI_other_pins_list pinList):
        DRV8462_StepperDriver(SPI_Port, pinList.chipSelect.port, pinList.chipSelect.pin,
                              pinList.nSleep.port, pinList.nSleep.pin,
                              pinList.mode.port, pinList.mode.pin,
                              pinList.enable.port, pinList.enable.pin,
                              pinList.nFault.port, pinList.nFault.pin,
                              pinList.step.port, pinList.step.pin){};
  DRV8462_StepperDriver(    
          //this constructor uses an existing spi object
          SPI_HandleTypeDef *SPI_handle, 
          GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
          GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
          GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
          GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
          GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin,
          GPIO_TypeDef *step_GPIO_Port, uint16_t step_Pin);
  // alternate constructor that lets you use a pin list struct
  DRV8462_StepperDriver(SPI_HandleTypeDef *SPI_handle, DRV8462SPI::TI_SPI_other_pins_list pinList):
        DRV8462_StepperDriver(SPI_handle, pinList.chipSelect.port, pinList.chipSelect.pin,
                              pinList.nSleep.port, pinList.nSleep.pin,
                              pinList.mode.port, pinList.mode.pin,
                              pinList.enable.port, pinList.enable.pin,
                              pinList.nFault.port, pinList.nFault.pin,
                              pinList.step.port, pinList.step.pin){};


  DRV8462_StepperDriver(SPI_HandleTypeDef *SPI_handle, GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin);
  
  /// Changes all of the driver's settings back to their default values.
  void resetSettings();

  /// Reads back the SPI configuration registers from the device and returns bitstring representing which registers are verified.
  /// 0x1FFF == all good
  uint16_t verifySettings();

  /// Re-writes the cached settings stored in this class to the device.
  void applySettings();

  /// Sets the driver's current scalar (TRQ_DAC), which scales the full current
  /// limit (as set by VREF) by the specified percentage. The available settings
  /// are multiples of 1/256.
  void setCurrentPercent(float percent);

  /// not implementing for now
  // void setCurrentMilliamps(uint16_t current, uint16_t fullCurrent = 2000)
  
  // enable low power sleep mode, system will not respond until wake
  void chip_sleep();

  // wake system, allow some time to pass for startup
  void chip_wake();

  // pulse nSleep pin to reset motor
  void chip_reset();

  /// Enables the driver (EN_OUT = 1).
  void enableDriver();

  /// Disables the driver (EN_OUT = 0).
  void disableDriver();

  /// Sets the driver's decay mode (DECAY).
  void setDecayMode(DRV8462DecayMode mode);

  /// Enables direction control through SPI (SPI_DIR = 1), allowing setDirection() to override the DIR pin.
  void enableSPIDirection();
  /// Sets the motor direction (DIR).

  void setDirection(bool value);
  /// Returns the cached value of the motor direction (DIR).

  bool getDirection();

  /// Disables direction control through SPI (SPI_DIR = 0), making the DIR pin control direction instead.
  void disableSPIDirection(); 

  /// Enables stepping through SPI (SPI_STEP = 1), allowing step() to override
  /// the STEP pin.
  void enableSPIStep();
  
  void enableStallDetection(uint16_t threshold = 0b11);
  void enableAutoMicrostep(uint8_t mode = 0b00);

  uint16_t getTrqCount();
  uint16_t getStallThreshold();
 
  /// Advances the indexer by one step (STEP = 1).
  void step();
  void finishStep();
  void processStepPulse() override;

  /// Disables stepping through SPI (SPI_STEP = 0), making the STEP pin control
  /// stepping instead.
  void disableSPIStep();

  /// Sets the driver's stepping mode (MICROSTEP_MODE).
  void setStepMode(DRV8462StepMode mode);
  void setStepMode(uint16_t mode);

  // return status of nFault pin
  bool checkFault();
  /// Reads the FAULT status register of the driver.
  uint8_t readFault();

  /// Reads the DIAG1 status register of the driver.
  uint8_t readDiag1();
  uint8_t readDiag2();
  /// Clears any fault conditions that are currently latched in the driver (CLR_FLT = 1).
  void clearFaults();

  /// Gets the cached value of a register. If the given register address is not valid, this function returns 0.
  uint8_t getCachedReg(DRV8462RegAddr address);

  /// Writes the specified value to a register after updating the cached value to match.
  void setReg(DRV8462RegAddr address, uint8_t value);

  void _forward() override;

  void _backward() override;

  void configurePins(){
      driver.configurePins();
  };

  enum StepInputMode {
      SPI,
      PIN
  };

protected:
  GPIO_TypeDef * _stepPinPort;
  uint16_t       _stepPinNumber;

  StepInputMode _stepInputMode = PIN;

  bool     _stepPulse  {false};
  uint32_t _pulseStart {0};
  const uint32_t PULSE_DURATION {1};

  uint8_t ctrl1, ctrl2, ctrl3, ctrl4, ctrl5, ctrl6, ctrl7, ctrl8, ctrl9, ctrl10, ctrl11, ctrl12, ctrl13, ctrl14;

  /// Returns a pointer to the variable containing the cached value for the
  /// given register.
  uint8_t * cachedRegPtr(DRV8462RegAddr address)
  {
    switch (address)
    {
      case DRV8462RegAddr::CTRL1:  return &ctrl1;
      case DRV8462RegAddr::CTRL2:  return &ctrl2;
      case DRV8462RegAddr::CTRL3:  return &ctrl3;
      case DRV8462RegAddr::CTRL4:  return &ctrl4;
      case DRV8462RegAddr::CTRL5:  return &ctrl5;
      case DRV8462RegAddr::CTRL6:  return &ctrl6;
      case DRV8462RegAddr::CTRL7:  return &ctrl7;
      case DRV8462RegAddr::CTRL8:  return &ctrl8;
      case DRV8462RegAddr::CTRL9:  return &ctrl9;
      case DRV8462RegAddr::CTRL10: return &ctrl10;
      case DRV8462RegAddr::CTRL11: return &ctrl11;
      case DRV8462RegAddr::CTRL12: return &ctrl12;
      case DRV8462RegAddr::CTRL13: return &ctrl13;
      case DRV8462RegAddr::CTRL14: return &ctrl14;
      default: return nullptr;
    }
  }

  /// Writes the cached value of the given register to the device.
  void writeCachedReg(DRV8462RegAddr address)
  {
    uint8_t * cachedReg = cachedRegPtr(address);
    if (!cachedReg) { return; }
    driver.writeReg(address, *cachedReg);
  }

public:
  /// This object handles all the communication with the DRV8711.  Generally,
  /// you should not need to use it in your code for basic usage of a
  /// High-Power Stepper Motor Driver, but you might want to use it to access
  /// more advanced settings that the HighPowerStepperDriver class does not
  /// provide functions for.
  DRV8462SPI driver = DRV8462SPI();

  // TI_SPI_Chip<DRV8462RegAddr> driver = TI_SPI_Chip<DRV8462RegAddr>();
};










#endif // MOTOR_DRV8462_H
