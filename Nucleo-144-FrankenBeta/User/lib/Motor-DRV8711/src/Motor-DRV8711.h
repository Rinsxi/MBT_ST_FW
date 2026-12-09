/** Motor-DRV8711.h
//
// Motor-DRC8711 uses code and structure from the drv8434s-arduino library 
// (https://github.com/pololu/drv8434s-arduino Copyright (c) 2022-2023 Pololu Corporation (www.pololu.com)) which is licensed under the MIT License.
// 
//  
//   Motor-DRC8711 is licensed under the MIT License. See the LICENSE file for details.
//   
//   @author Pierre V. Baudin
//   @date 09-25-2023
*/


#ifndef MOTOR_DRV8711_H
#define MOTOR_DRV8711_H

// #include "main.h"
#include <cstdint>
#include "TI-SPI-Chip.h"
#include "stm32f4xx_hal.h"
// #include "AdvancedStepControl.h"
#include "FlexyStepper.h"
#include "retStatus.h"
// #include "StepperControlBase.h"
// #include "stm32f4xx_hal_spi.h"

//give debug serial access through ARM semihosting
#ifdef MONITOR_DEBUG
// #define LOG(...) printf(__VA_ARGS__  "\r\n")
#define LOG(fmt, ...) do { \
    printf(fmt "\r\n", ##__VA_ARGS__); \
} while (0)
#else
#define LOG(...) asm("nop")
#endif

// Register addresses
enum class DRV8711RegAddr : uint8_t
{
  CTRL   = 0x00,  
  TORQUE = 0x01,
  OFF    = 0x02,
  BLANK  = 0x03,  
  DECAY  = 0x04,  
  STALL  = 0x05,  
  DRIVE  = 0x06,  
  STATUS = 0x07
};


class DRV8711SPI : public TI_SPI_Chip
{
public:
  uint16_t readReg(DRV8711RegAddr address){ return readReg((uint8_t)address); };
  uint16_t readReg(uint8_t address);
  uint16_t writeReg(DRV8711RegAddr address, uint16_t value) { return writeReg((uint8_t)address, value); };
  // DRV8711 uses 1bit r/w, 3 bit addressing and, 12 bit data, so we need a write reg function that takes a 16bit value
  uint16_t writeReg(uint8_t address, uint16_t value); 

  void configurePins() override;
  void setSpiPhaseAndPol() override;
};

/// Possible arguments to setStepMode().
enum class DRV8711StepMode : uint8_t
{
  // Full step 71% current
  FullStep = 0b0000,

  // Half Step
  HalfStep = 0b0001,

  // 1/4
  MicroStep4 = 0b0010,
  // 1/8
  MicroStep8   = 0b0011,
  MicroStep16  = 0b0100,
  MicroStep32  = 0b0101,
  MicroStep64  = 0b0110,
  MicroStep128 = 0b0111,
  MicroStep256 = 0b1000,
};

enum class DRV8711DecayMode : uint8_t {
  //Force slow decay at all times
  ForceSlow                   = 0b000,
  //Slow decay for increasing current, mixed decay for decreasing current (indexer mode only)
  VariableSlowDecMixed        = 0b001,
  //Force Fast decay at all times`
  ForceFast                   = 0b010,
  // Use Mixed Decay at all times
  ForceMixed                  = 0b011,
  // Slow decay for increasing current, auto mixed decay for decreasing current (indexer mode only)
  VariableSlowDecAutoMixed    = 0b100,
  //auto mixed decay
  AutoMixed                   = 0b101,

};

enum class DRV8711CtrlRegister : uint16_t
{
  ENBL_MSK        = (1 << 0),
  RDIR_MSK        = (1 << 1),
  RSTEP_MSK       = (1 << 2),
  MODE_MSK        = (0xF << 3),
  EXSTALL_MSK     = (1 << 7),
  ISGAIN_MSK      = (0x3 << 8),
  DTIME_MSK       = (0x3 << 10)
};



enum class DRV8711StatusRegister : uint16_t
{
  OTS_MSK     = (1 << 0),  // Overtemperature shutdown
  AOCP_MSK    = (1 << 1),  // Channel A overcurrent shutdown
  BOCP_MSK    = (1 << 2),  // Channel B overcurrent shutdown
  APDF_MSK    = (1 << 3),  // Channel A predriver fault
  BPDF_MSK    = (1 << 4),  // Channel B predriver fault
  UVLO_MSK    = (1 << 5),  // Undervoltage lockout
  STD_MSK     = (1 << 6),  // Stall detected (read-only)
  STDLAT_MSK  = (1 << 7),  // Latched stall detect
  ALL_MSK     = (STDLAT_MSK | STD_MSK | UVLO_MSK | BPDF_MSK 
                  | APDF_MSK | BOCP_MSK | AOCP_MSK | OTS_MSK)
  // Bits 8-11 reserved
};

// Define a struct to represent the individual Status Register bits for easier access and bitfield handling
struct DRV8711StatusFlagsStruct
{
  uint16_t status                     ;
  bool ovrTempShutdown                ; // Overtemperature shutdown (bit 0)
  bool ovrCurrntShutdownA             ; // Channel A overcurrent shutdown (bit 1)
  bool ovrCurrntShutdownB             ; // Channel B overcurrent shutdown (bit 2)
  bool preDrvrFaultA                  ; // Channel A predriver fault (bit 3)
  bool preDrvrFaultB                  ; // Channel B predriver fault (bit 4)
  bool underVoltagLockout             ; // Undervoltage lockout (bit 5)
  bool stallDetected                  ; // Stall detected (bit 6)
  bool latchedStallDetected           ; // Latched stall detect (bit 7)
  bool clearableFault                 ;            //Set this value if there is a clearable fault
  bool faultDetected                  ; // set this if any of the above are set
};

// Optionally, provide an alias for the struct for easier usage
using DRV8711StatusFlags = DRV8711StatusFlagsStruct;



/// This class provides high-level functions for controlling a DRV8711 stepper
/// motor driver.
class DRV8711_StepperDriver : public FlexyStepper
{
public:
  /// The default constructor.
  // DRV8711_StepperDriver(    
  //         //SPI_port is SPI1, SPI2, SPI3, etc. not a full spi handle object
  //         //this constructor creates the spi handle object
  //         SPI_TypeDef  *SPI_Port, 
  //         GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
  //         GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
  //         GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
  //         GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
  //         GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin,
  //         GPIO_TypeDef *step_GPIO_Port, uint16_t step_Pin);
  //         
  //
  // // alternate constructor that lets you use a pin list struct
  // DRV8711_StepperDriver(SPI_TypeDef *SPI_Port, DRV8711SPI::TI_SPI_other_pins_list pinList):
  //       DRV8711_StepperDriver(SPI_Port, pinList.chipSelect.port, pinList.chipSelect.pin,
  //                             pinList.nSleep.port, pinList.nSleep.pin,
  //                             pinList.mode.port, pinList.mode.pin,
  //                             pinList.enable.port, pinList.enable.pin,
  //                             pinList.nFault.port, pinList.nFault.pin,
  //                             pinList.step.port, pinList.step.pin){};
  DRV8711_StepperDriver(    
          //this constructor uses an existing spi object
          SPI_HandleTypeDef *SPI_handle, 
          GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
          GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
          GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
          GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
          GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin,
          GPIO_TypeDef *step_GPIO_Port, uint16_t step_Pin,
          bool useHwPwm = true);

  // alternate constructor that lets you use a pin list struct
  //
  DRV8711_StepperDriver(SPI_HandleTypeDef *SPI_handle, DRV8711SPI::TI_SPI_other_pins_list pinList, bool useHwPwm = true):
        DRV8711_StepperDriver(SPI_handle, pinList.chipSelect.port, pinList.chipSelect.pin,
                              pinList.nSleep.port, pinList.nSleep.pin,
                              pinList.mode.port, pinList.mode.pin,
                              pinList.enable.port, pinList.enable.pin,
                              pinList.nFault.port, pinList.nFault.pin,
                              pinList.step.port, pinList.step.pin,
                              useHwPwm){};
  // DRV8711_StepperDriver(SPI_HandleTypeDef *SPI_handle, GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin);
  
  /// Changes all of the driver's settings back to their default values.
  void resetSettings();

  /// Reads back the SPI configuration registers from the device and returns bitstring representing which registers are verified.
  uint16_t verifySettings();

  /// Re-writes the cached settings stored in this class to the device.
  void applySettings();

  /// Sets the driver's current scalar (TRQ_DAC), which scales the full current
  /// limit (as set by VREF) by the specified percentage. The available settings
  /// are multiples of 1/256.
  void setCurrentPercent(float percent);

  /** @brief  Check that correct torque value is set
   *
   *  @param  void 
   *  @return bool - boolean value returns true if correct torque value is set
   */
  RetStatus isTorqueSet(void);

  RetStatus isDirectionSet(void);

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
  void setDecayMode(DRV8711DecayMode mode);

  void setDecayTime(uint8_t time);
  void setTimeOff(uint8_t time);
  void setTripBlankTime(uint8_t time);
  void setAdaptiveBlanking(bool on);
  void setISenseGain(uint8_t gain);
  void setStallThreshold(uint8_t threshold, uint8_t filter = 0);

  void setDirection(bool value);
  /// Returns the cached value of the motor direction (DIR).

  bool getDirection();

  /// Enables stepping through SPI (SPI_STEP = 1), allowing step() to override
  /// the STEP pin.
  void enableSPIStep();
 
  enum StepInputMode {
      SPI,
      PIN,
      PWM,
  };
  /// Advances the indexer by one step (STEP = 1).
  void step();

  // finishes step pulse
  void finishStep();

  void processStepPulse() override;

  /// Disables stepping through SPI (SPI_STEP = 0), making the STEP pin control
  /// stepping instead.
  void disableSPIStep();

  /// Sets the driver's stepping mode (MICROSTEP_MODE).
  void setStepMode(DRV8711StepMode mode);
  void setStepMode(uint16_t mode);

  /// Reads the status register of the driver.
  void readStatus(DRV8711StatusFlags & statusFlags);

  uint16_t readStatus();

  uint16_t readTorque();

  uint16_t readCtrl();

  /// Clears any fault conditions that are currently latched in the driver (CLR_FLT = 1).
  void clearFaults();

  // poll fault pin
  bool checkFault();
  /// Gets the cached value of a register. If the given register address is not valid, this function returns 0.
  uint16_t getCachedReg(DRV8711RegAddr address);

  /// Writes the specified value to a register after updating the cached value to match.
  void setReg(DRV8711RegAddr address, uint16_t value);

  uint16_t readRawReg(DRV8711RegAddr address){
      return driver.readReg(address);
  }

  void _forward() override;

  void _backward() override;
     
  void configurePins(){
      driver.configurePins();
  };
  
  bool runMotor();

  bool motorStalled();

  bool flagSet(uint16_t reg, uint16_t mask);

protected:

  GPIO_TypeDef * _stepPinPort;
  uint16_t       _stepPinNumber;

  bool _useHwPwm {false};

  bool _motorHot {false};

  StepInputMode _stepInputMode = PIN;

  bool     _stepPulse  {false};
  uint32_t _pulseStart {0};
  const uint32_t PULSE_DURATION {1};

  uint16_t ctrl, torque, off, blank, decay, stall, drive, status;

  /// Returns a pointer to the variable containing the cached value for the
  /// given register.
  uint16_t * cachedRegPtr(DRV8711RegAddr address)
  {
    switch (address)
    {
      case DRV8711RegAddr::CTRL:    return &ctrl;
      case DRV8711RegAddr::TORQUE:  return &torque;
      case DRV8711RegAddr::OFF:     return &off;
      case DRV8711RegAddr::BLANK:   return &blank;
      case DRV8711RegAddr::DECAY:   return &decay;
      case DRV8711RegAddr::STALL:   return &stall;
      case DRV8711RegAddr::DRIVE:   return &drive;
      case DRV8711RegAddr::STATUS:  return &status;
      default: return nullptr;
    }
  }

  /// Writes the cached value of the given register to the device.
  void writeCachedReg(DRV8711RegAddr address)
  {
    uint16_t * cachedReg = cachedRegPtr(address);
    if (!cachedReg) { return; }
    driver.writeReg(address, *cachedReg);
  }


private:
  /// This object handles all the communication with the DRV8711.  Generally,
  /// you should not need to use it in your code for basic usage of a
  /// High-Power Stepper Motor Driver, but you might want to use it to access
  /// more advanced settings that the HighPowerStepperDriver class does not
  /// provide functions for.
  DRV8711SPI driver = DRV8711SPI();
};










#endif // MOTOR_DRV8711_H
