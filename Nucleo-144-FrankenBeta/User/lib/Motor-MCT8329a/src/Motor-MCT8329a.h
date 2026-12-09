/** Motor-MCT8329a.h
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


#ifndef MOTOR_MCT8329a_H
#define MOTOR_MCT8329a_H

#include <cstdint>
// #include "stm32f4xx_hal.h"
#include "i2cBus.h"
#include "hwPwm.h"
#include "I2cMultiplexer.h"
#include "SubStateMachines.h"
#include "StateMachineEvent.h"
#include "SmartTimer.h"
#include "msgTables.h"

#include <functional>

//give debug serial access through ARM semihosting
#ifdef MONITOR_DEBUG
// #define LOG(...) printf(__VA_ARGS__  "\r\n")
#define LOG(fmt, ...) do { \
    printf(fmt "\r\n", ##__VA_ARGS__); \
} while (0)
#else
#define LOG(...) asm("nop")
#endif

enum MCT8329aMotorState : uint8_t
{
  SYSTEM_IDLE      = 0x0,
  MOTOR_START      = 0x1,
  MOTOR_RUN        = 0x2,
  SYSTEM_INIT      = 0x3,
  MOTOR_IPD        = 0x4,
  MOTOR_ALIGN      = 0x5,
  MOTOR_IDLE       = 0x6,
  MOTOR_STOP       = 0x7,
  FAULT            = 0x8,
  MOTOR_DIRECTION  = 0x9,
  HALL_ALIGN       = 0xA,
  INVALID_STATE    = 0xB,
  MOTOR_CALIBRATE  = 0xC,
  MOTOR_DESCEL     = 0xD,
  MOTOR_BRAKE      = 0xE,
  SLEEP            = 0xF,
  NUM_STATES,
};

// Register addresses
enum class MCT8329aRegAddr : uint32_t
{
    ISD_CONFIG               = 0x80, // algorithm config registers
    MOTOR_STARTUP1           = 0x82,
    MOTOR_STARTUP2           = 0x84,
    CLOSED_LOOP1             = 0x86,
    CLOSED_LOOP2             = 0x88,
    CLOSED_LOOP3             = 0x8A,
    CLOSED_LOOP4             = 0x8C,
    CONST_SPEED              = 0x8E,
    CONST_PWR                = 0x90,
    DEG_TWO_PH_PROFILE       = 0x96,
    DEG_THREE_PH_PROFILE     = 0x98,
    REF_PROFILES1            = 0x9A,
    REF_PROFILES2            = 0x9C,
    REF_PROFILES3            = 0x9E,
    REF_PROFILES4            = 0xA0,
    REF_PROFILES5            = 0xA2,
    REF_PROFILES6            = 0xA4,
    FAULT_CONFIG1            = 0x92, /// fault_config registers
    FAULT_CONFIG2            = 0x94, 
    PIN_CONFIG1              = 0xA6, /// hardware_configuration registers
    PIN_CONFIG2              = 0xA8,
    DEVICE_CONFIG            = 0xAA,
    GD_CONFIG1               = 0xAC, ///Gate_driver_configuration registers
    GD_CONFIG2               = 0xAE,
    GATE_DRIVER_FAULT_STATUS = 0xE0, /// Fault_Status registers 
    CONTROLLER_FAULT_STATUS  = 0xE2,
    ALGO_CTRL1               = 0xE6, /// ALGO_CONTROL register for some reason all caps in the datasheet
    DEVICE_CTRL              = 0xE8, /// Device_Control Register
    SYS_STATUS1              = 0xE4, /// System_Status registers
    SYS_STATUS2              = 0xEA,
    SYS_STATUS3              = 0xEC,
    INPUT_DUTY                = 0x40C,
    CURRENT_DUTY              = 0x512,
    SET_DUTY                  = 0x522,
    MOTOR_SPEED_PU            = 0x5CE,
    DC_BUS_POWER_PU           = 0x714,

};

class MCT8329aI2C 
{
public:
  MCT8329aI2C(){}

  MCT8329aI2C(I2CBus * i2cBus):_i2c{i2cBus} {   }
  
  void init(I2CBus * i2cBus){_i2c = i2cBus;};

  void configureBus();

  uint32_t  readReg(MCT8329aRegAddr address){ return readReg(static_cast<uint32_t>(address)); };
  uint32_t  readReg(uint32_t address);

  // void selectChip(){};
  // void deselectChip(){};

  // void configurePins();

  void      writeReg16(MCT8329aRegAddr address, uint16_t value) { return writeReg16(static_cast<uint8_t>(address), value); };
  void      writeReg16(uint8_t address, uint16_t value);

  void      writeReg32(MCT8329aRegAddr address, uint32_t value) { return writeReg32(static_cast<uint8_t>(address), value); };
  void      writeReg32(uint8_t address, uint32_t value);
  
  void      writeReg64(MCT8329aRegAddr address, uint64_t value) { return writeReg64(static_cast<uint8_t>(address), value); };
  void      writeReg64(uint8_t address, uint64_t value);
 
  void      setTargetAddress(uint16_t address){ _addr = address; };

  bool      deviceAtAddress(uint16_t deviceI2cAddress);

  void      changeI2cAddress(uint16_t oldAddress, uint16_t newAddress);
  
  void      saveRegistersToEeprom();

  void      enableSleepMode(uint16_t deviceI2cAddress);

  static void  connectMux(I2cMultiplexer * mux){
    _mux = mux;
  }

  void      setMuxChannel(I2cMultiplexer::Channel channel){
    _channel = channel;
  }

  // void configurePins() override;
private:

    
  uint8_t _calculateCRC(uint8_t crc, const uint8_t *data, uint8_t length);
  uint8_t _calculateCrcRead(const uint8_t *data1, uint8_t length1, const uint8_t *data2,  uint8_t length2); 
  uint8_t _calculateCrcWrite(const uint8_t *data, uint8_t length);

  I2CBus * _i2c;
   
  inline static I2cMultiplexer * _mux {nullptr};
  I2cMultiplexer::Channel _channel {I2cMultiplexer::ALL_OFF};
  
  uint16_t _addr = 0x60;
};

class MCT8329a_BldcDriver 
{
public:
  static void SetSystemTimer(uint32_t (*millis)()){
    _millis = millis;
  }; 

  struct pin {
    GPIO_TypeDef *port;
    uint16_t pin;
  };

  struct PinList{
    pin wake;
    pin drvOff;
    pin nFault;
    pin dir;
    // pin brake;
  };
  /// The default constructor.
  // MCT8329a_BldcDriver(    
  //         //I2C_port is I2C1, I2C2, I2C3, etc. not a full spi handle object
  //         //this constructor creates the spi handle object
  //         I2C_TypeDef  *I2C_Port, 
  //         GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
  //         GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
  //         GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
  //         GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin); 
  //
  // // alternate constructor that lets you use a pin list struct
  // MCT8329a_BldcDriver(I2C_TypeDef *I2C_Port, MCT8329aI2C::TI_I2C_other_pins_list pinList):
  //       MCT8329a_BldcDriver(I2C_Port, pinList.chipSelect.port, pinList.chipSelect.pin,
  //                             pinList.nSleep.port, pinList.nSleep.pin,
  //                             pinList.mode.port, pinList.mode.pin,
  //                             pinList.enable.port, pinList.enable.pin){};
  //
  // MCT8329a_BldcDriver(I2C_HandleTypeDef *I2C_handle, GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin);

  MCT8329a_BldcDriver(const char * name, I2CBus * I2C_bus_handle, PinList controlPins,  uint16_t i2caddr= 0x60, HwPwm * pwm = nullptr, I2cMultiplexer::Channel muxChannel=I2cMultiplexer::Channel::ALL_OFF);
 
  MCT8329a_BldcDriver(){};
    
  /// This object handles all the communication with the MCT8329a. 
  MCT8329aI2C driver = MCT8329aI2C();

  void connectMux(I2cMultiplexer * mux){
    driver.connectMux(mux);
  }

  void setPins(PinList controlPins);

  void setTargetAddress(uint16_t address){ driver.setTargetAddress(address); };  

  /// Changes all of the driver's settings back to their default values.
  void resetSettings();

  /// Reads back the I2C configuration registers from the device and returns bitstring representing which registers are verified.
  uint32_t verifySettings();

  /// Re-writes the cached settings stored in this class to the device.
  void applySettings();

  void changeI2cAddress(uint16_t oldAddress, uint16_t newAddress);

  void               updateInternalState();
  MCT8329aMotorState getInternalState();

  void setTestChipFreeze(uint32_t freezeCount)
  {
    _testFreezeCount = freezeCount;
    _testChipFreeze = (_testFreezeCount > 0);
  }

  uint16_t getMeasuredSpeed();

  bool isMotorHealthy();
  void enableLogStatusRegisters(void);
  void disableLogStatusRegisters(void);
  void logRegistersOverride(bool enable);
  bool toggleExtraLogs() { _enableExtraLogs = !_enableExtraLogs; return _enableExtraLogs; }

  // void setCurrentMilliamps(uint16_t current, uint16_t fullCurrent = 2000)
  
  //
  // /// Enables the driver (EN_OUT = 1).
  // void enableDriver();
  //
  // /// Disables the driver (EN_OUT = 0).
  // void disableDriver();

  // void enableI2CDirection();
  // void setSpeed(float percent);
  void setSpeed(uint32_t percent10x);
  /// Sets the motor direction (DIR).


  void setDirection(bool value);
  /// Returns the cached value of the motor direction (DIR).

  bool getDirection();

  void disableI2CDirection(); 

  void enableI2cMotorControl();
 
  void disableI2cMotorControl();
  //
  // /// Reads the status register of the driver.
  // uint16_t readStatus();

  void chip_sleep();

  bool isChipFrozen(void);
  void clearChipFrozen(void);
  void checkRegistersFrozen(void);
  void chip_wake();
  void testChipFreeze(void);

  void chip_reset();
  /// Clears any fault conditions that are currently latched in the driver (CLR_FLT = 1).
  void clearFaults();
  void logRegisters(void);

  // Gets the hardware register
  uint32_t getReg(MCT8329aRegAddr address) {return driver.readReg(address); };

  /// Gets the cached value of a register. If the given register address is not valid, this function returns 0.
  uint32_t getCachedReg(MCT8329aRegAddr address){
    uint32_t * cachedReg = cachedRegPtr(address);
    if (!cachedReg) { return 0; }
    return *cachedReg;
  }
  /// Writes the specified value to a register after updating the cached value to match.
  bool setReg(MCT8329aRegAddr address, uint32_t value);
     
  void setMinSpeedPct10x(uint32_t minSpeed){
    if(minSpeed > 1000 ){
      _minSpeedPct10x = 1000;
    } else {
      _minSpeedPct10x = minSpeed;
    }
  }
  void setMaxSpeedPct10x(uint32_t maxSpeed){
    if(maxSpeed > 1000 ){
      _maxSpeedPct10x = 1000;
    } else {
      _maxSpeedPct10x = maxSpeed;
    }
  }

  uint32_t getMinSpeedPct10x() const { return _minSpeedPct10x; }
  uint32_t getMaxSpeedPct10x() const { return _maxSpeedPct10x; }

  void setClampDutyCyclePct10x(uint32_t clampDutyCycle)
  {
    if(clampDutyCycle > 1000 )
    {
      _clampDutyCyclePct10x = 1000;
    }else{
      _clampDutyCyclePct10x = clampDutyCycle;
    }
  }

  void pauseComms();
  void resumeComms();

  // void selfTest();

  // void _forward() override;

  // void _backward() override;
 
  static void setLogStatusRegisters(){

  }

  static uint32_t (*_millis)();

  bool measuredSpeedChanged() {
    return _measuredSpeedChanged;
  }
  uint32_t lastSpeedChangeTime() {
    return _lastSpeedChangeTime;
  }
   
  int32_t getLastSpeedCommand()
  {
    return _lastSpeedCommand;
  }
  MCT8329aMotorState getTargetMotorState(){
    return _expectedMotorState;
  }

  DigitalOutput * const TriggerOut  = new DigitalOutput( GPIO::PC9 );
  DigitalOutput      *_triggerOut     {nullptr};

  /*  current read registers   */
  uint32_t            _sysStatus1             {0};
  uint32_t            _sysStatus2             {0};
  uint32_t            _sysStatus3             {0};
  uint32_t            _gateDriverFaultStatus  {0};
  uint32_t            _controllerFaultStatus  {0};
protected:

  bool _logStatusRegistersOverride  { false };
  bool _logStatusRegisters          { false };
  bool _enableExtraLogs             { false };
  bool _logAlgorithmRegisters;
  uint32_t _lastLogTime {0};
  const uint32_t LOG_TIMEOUT {5 * 1000 * 1000}; // 5 seconds
  MCT8329aMotorState _lastMotorState;
  MCT8329aMotorState _curMotorState;
  MCT8329aMotorState _expectedMotorState;
  uint32_t           _lastStateTransitionTime;
  uint32_t           _maxSpeedPct10x {1000};
  uint32_t           _minSpeedPct10x {0};
  uint32_t           _clampDutyCyclePct10x {1000};
  uint32_t           _lastSpeedCommand {0};
  uint32_t           _lastSpeedChangeTime {0};
  uint16_t           _lastMeasuredSpeed{0};
  uint16_t           _measuredSpeed {0};
  bool               _measuredSpeedChanged {false};
  const uint32_t     SETTLING_TIME {4000}; // 4 seconds
  const uint32_t     STOPPING_TIME {15000}; // 15 seconds

  PinList            _controlPins {NULL};
  HwPwm *            _hwPwm {nullptr};

  bool               _chipAwake {true};
  bool               _pauseComms{false};

  void configurePins();

  enum class MCT8329aRegDefaultValues : uint32_t
  {
      ISD_CONFIG               = 0x7F404D02,
      MOTOR_STARTUP1           = 0x6C9265B7,
      MOTOR_STARTUP2           = 0x332D3295,
      CLOSED_LOOP1             = 0x1025E600,
      CLOSED_LOOP2             = 0x02A1A428,
      CLOSED_LOOP3             = 0x34C92001,
      CLOSED_LOOP4             = 0x001AC953,
      CONST_SPEED              = 0x30010000,
      CONST_PWR                = 0x1F400640,
      DEG_TWO_PH_PROFILE       = 0x24DB7200,
      DEG_THREE_PH_PROFILE     = 0x48DB6946,
      REF_PROFILES1            = 0x032184A6,
      REF_PROFILES2            = 0x34C80AFC,
      REF_PROFILES3            = 0x4787D70C,
      REF_PROFILES4            = 0x000C9932,
      REF_PROFILES5            = 0x1F6BF200,
      REF_PROFILES6            = 0x00708000,
      FAULT_CONFIG1            = 0x71783604,
      FAULT_CONFIG2            = 0x7C85C00A,
      GD_CONFIG1               = 0x000600FC,
      GD_CONFIG2               = 0x00000000,
      GATE_DRIVER_FAULT_STATUS = 0x00000000,
      CONTROLLER_FAULT_STATUS  = 0x00000000,
      ALGO_CTRL1               = 0x00000000,
      DEVICE_CTRL              = 0x7FFF8000 & 0x80FF,//clear speed
      PIN_CONFIG1              = 0x20600002,
      PIN_CONFIG2              = 0x3E0020AA,
      DEVICE_CONFIG            = 0x27100808,
      SYS_STATUS1              = 0x01E2FFFE,
      SYS_STATUS2              = 0x20010980,
      SYS_STATUS3              = 0x001D0167
  };
  //cached register values
  uint32_t  isd_config               ; 
  uint32_t  motor_startup1           ; 
  uint32_t  motor_startup2           ; 
  uint32_t  closed_loop1             ; 
  uint32_t  closed_loop2             ; 
  uint32_t  closed_loop3             ; 
  uint32_t  closed_loop4             ; 
  uint32_t  const_speed              ; 
  uint32_t  const_pwr                ; 
  uint32_t  deg_two_ph_profile       ; 
  uint32_t  deg_three_ph_profile     ; 
  uint32_t  ref_profiles1            ; 
  uint32_t  ref_profiles2            ; 
  uint32_t  ref_profiles3            ; 
  uint32_t  ref_profiles4            ; 
  uint32_t  ref_profiles5            ; 
  uint32_t  ref_profiles6            ; 
  uint32_t  fault_config1            ; 
  uint32_t  fault_config2            ; 
  uint32_t  pin_config1              ; 
  uint32_t  pin_config2              ; 
  uint32_t  device_config            ; 
  uint32_t  gd_config1               ; 
  uint32_t  gd_config2               ; 
  uint32_t  gate_driver_fault_status ; 
  uint32_t  controller_fault_status  ; 
  uint32_t  algo_ctrl1               ; 
  uint32_t  device_ctrl              ; 
  uint32_t  sysStatus1               ; 
  uint32_t  sysStatus2               ; 
  uint32_t  sysStatus3               ;


  /// Returns a pointer to the variable containing the cached value for the
  /// given register.
  uint32_t* cachedRegPtr(MCT8329aRegAddr address)
  {
      switch (address)
      {
        case      MCT8329aRegAddr::ISD_CONFIG:                return    &isd_config;
        case      MCT8329aRegAddr::MOTOR_STARTUP1:            return    &motor_startup1;
        case      MCT8329aRegAddr::MOTOR_STARTUP2:            return    &motor_startup2;
        case      MCT8329aRegAddr::CLOSED_LOOP1:              return    &closed_loop1;
        case      MCT8329aRegAddr::CLOSED_LOOP2:              return    &closed_loop2;
        case      MCT8329aRegAddr::CLOSED_LOOP3:              return    &closed_loop3;
        case      MCT8329aRegAddr::CLOSED_LOOP4:              return    &closed_loop4;
        case      MCT8329aRegAddr::CONST_SPEED:               return    &const_speed;
        case      MCT8329aRegAddr::CONST_PWR:                 return    &const_pwr;
        case      MCT8329aRegAddr::DEG_TWO_PH_PROFILE:        return    &deg_two_ph_profile;
        case      MCT8329aRegAddr::DEG_THREE_PH_PROFILE:      return    &deg_three_ph_profile;
        case      MCT8329aRegAddr::REF_PROFILES1:             return    &ref_profiles1;
        case      MCT8329aRegAddr::REF_PROFILES2:             return    &ref_profiles2;
        case      MCT8329aRegAddr::REF_PROFILES3:             return    &ref_profiles3;
        case      MCT8329aRegAddr::REF_PROFILES4:             return    &ref_profiles4;
        case      MCT8329aRegAddr::REF_PROFILES5:             return    &ref_profiles5;
        case      MCT8329aRegAddr::REF_PROFILES6:             return    &ref_profiles6;
        case      MCT8329aRegAddr::ALGO_CTRL1:                return    &algo_ctrl1;
        case      MCT8329aRegAddr::DEVICE_CTRL:               return    &device_ctrl;
        case      MCT8329aRegAddr::FAULT_CONFIG1:             return    &fault_config1;
        case      MCT8329aRegAddr::FAULT_CONFIG2:             return    &fault_config2;
        case      MCT8329aRegAddr::GATE_DRIVER_FAULT_STATUS:  return    &gate_driver_fault_status;
        case      MCT8329aRegAddr::CONTROLLER_FAULT_STATUS:   return    &controller_fault_status;
        case      MCT8329aRegAddr::GD_CONFIG1:                return    &gd_config1;
        case      MCT8329aRegAddr::GD_CONFIG2:                return    &gd_config2;
        case      MCT8329aRegAddr::PIN_CONFIG1:               return    &pin_config1;
        case      MCT8329aRegAddr::PIN_CONFIG2:               return    &pin_config2;
        case      MCT8329aRegAddr::DEVICE_CONFIG:             return    &device_config;
        case      MCT8329aRegAddr::SYS_STATUS1:               return    &sysStatus1;
        case      MCT8329aRegAddr::SYS_STATUS2:               return    &sysStatus2;
        case      MCT8329aRegAddr::SYS_STATUS3:               return    &sysStatus3;
        default:  return                                            nullptr;
      }
    }

  /// Writes the cached value of the given register to the device.
  void writeCachedReg(MCT8329aRegAddr address)
  {
    uint32_t * cachedReg = cachedRegPtr(address);
    if (!cachedReg) { return; }

    driver.writeReg32(address, *cachedReg);
  }


  I2CBus _i2c;
  char const * _nameStr {"placeholder"};

private:

/* currently polling registers 2x per second so 40 counts = 20 seconds */
static constexpr uint32_t FROZEN_COUNT_MAX  = 40;
static constexpr uint32_t RECOVERY_COUNT_THRESH  = 3;
uint32_t _frozenCount = 0;
bool _chipFrozen = false;
bool               _testChipFreeze { false };
uint32_t           _testFreezeCount { 0 };

typedef struct
{
  /* add other register values here as needed */
  uint8_t i2cTargetAddress;
  /* add other register values here as needed */
}MCT8329aPinConfig2_t;

typedef struct
{
  bool driverFault;
  bool pwrOn;
  bool ocpVdsFault;
  bool ocpSnsFault;
  bool bstUvFault;
  bool gvddUvFault;
  bool drvOff;
}MCT8329aGateDriverFaultStatus_t;

// Structure for all bit fields of Controller Fault Status register
typedef struct
{
    bool controllerFault;       // Bit 31
    bool ipdFreqFault;          // Bit 29
    bool ipdT1Fault;            // Bit 28
    bool abnSpeed;              // Bit 23
    bool lossOfSync;            // Bit 22
    bool noMtr;                 // Bit 21
    bool mtrLck;                // Bit 20
    bool cbcILimit;             // Bit 19
    bool lockILimit;            // Bit 18
    bool mtrUnderVoltage;       // Bit 17
    bool mtrOverVoltage;        // Bit 16
    bool stlEn;                 // Bit 2
    bool stlStatus;             // Bit 1
    bool appReset;              // Bit 0
} MCT8329aControllerFaultStatus_t;

// Structure for all SYS_STATUS1 Register Bitfields
typedef struct
{
    float voltMag;         // Bits 31-16: Applied DC input voltage (VOLT_MAG / 10 = V)
    float speedCmd;        // Bits 15-1: Decoded speed command (SPEED_CMD / 32767 * 100 = %)
    bool i2cEntryStatus;      // Bit 0: I2C entry status
} MCT8329aSysStatus1_t;


// Structure for all SYS_STATUS2 Register Bitfields
typedef struct
{
    uint8_t state;         // Bits 31-28: State machine status (4 bits)
    bool stlFault;         // Bit 17: STL fault status (0=Pass, 1=Fail)
    float motorSpeed;   // Bits 15-0: Speed output (motor electrical Hz = MOTOR_SPEED / 10)
} MCT8329aSysStatus2_t;

// Structure for all SYS_STATUS3 Register Bitfields
typedef struct
{
    float dcBusCurr;    // Bits 31-16: DC bus current (A) = DC_BUS_CURR / 256
    float dcBattPow;    // Bits 15-0: Battery (input) power (W) = DC_BATT_POW / 64
} MCT8329aSysStatus3_t;


// Structure for all INPUT_DUTY Register Bitfields
typedef struct
{
    float inputDuty; // Bits 31-0: 32-bit value indicating duty cycle
} MCT8329aInputDuty_t;

// Structure for all CURRENT_DUTY Register Bitfields
typedef struct
{
    float currentDuty; // Bits 31-0: 32-bit value indicating the duty cycle currently being applied
} MCT8329aCurrentDuty_t;

// Structure for all SET_DUTY Register Bitfields
typedef struct
{
    float setDuty; // Bits 31-0: 32-bit value indicating the duty cycle that the existing state (start up, OL, CL) of algorithm
} MCT8329aSetDuty_t;

// Structure for all MOTOR_SPEED_PU Register Bitfields
typedef struct
{
    float motorSpeedPu; // Bits 31-0: 32-bit value indicating the speed of the motor (PU)
} MCT8329aMotorSpeedPu_t;

// Structure for all DC_BUS_POWER_PU Register Bitfields
typedef struct
{
    float dcBusPowerPu; // Bits 31-0: 32-bit value indicating the power drawn by the motor (functional in closed loop)
} MCT8329aDcBusPowerPu_t;

  MCT8329aPinConfig2_t _pinConfig2Obj;
  MCT8329aSysStatus1_t _sysStatus1Obj;
  MCT8329aSysStatus2_t _sysStatus2Obj;
  MCT8329aSysStatus3_t _sysStatus3Obj;
  MCT8329aInputDuty_t _inputDuty;
  MCT8329aCurrentDuty_t _currentDuty;
  MCT8329aSetDuty_t _setDuty;
  MCT8329aMotorSpeedPu_t _motorSpeedPu;
  MCT8329aDcBusPowerPu_t _dcBusPowerPu;

  void getPinConfig2();
  void updateGateDriverFaultStatus();
  void updateControllerFaultStatus();
  void updateSystemStatus1();
  void updateSystemStatus2();
  void updateSystemStatus3();
  void updateStatusRegisters(void);
  void clearChipFaults(void);
  void updateInputDuty();
  void updateCurrentDuty();
  void updateSetDuty();
  void updateMotorSpeedPu();
  void updateDcBusPowerPu();

  const char * _motorStateValues[MCT8329aMotorState::NUM_STATES] = 
  {
    "SYSTEM_IDLE"     ,
    "MOTOR_START"     ,
    "MOTOR_RUN"       ,
    "SYSTEM_INIT"     ,
    "MOTOR_IPD"       ,
    "MOTOR_ALIGN"     ,
    "MOTOR_IDLE"      ,
    "MOTOR_STOP"      ,
    "FAULT"           ,
    "MOTOR_DIRECTION" ,
    "HALL_ALIGN"      ,
    "INVALID_STATE"   ,
    "MOTOR_CALIBRATE" ,
    "MOTOR_DESCEL"    ,
    "MOTOR_BRAKE"     ,
    "SLEEP"           ,
  };
};

class BodineMotor : public MCT8329a_BldcDriver {
  public:
    // BodineMotor(I2CBus * i2c) : MCT8329a_BldcDriver(i2c){};
    BodineMotor(const char * name, I2CBus * I2C_bus_handle,   PinList controlPins, uint16_t i2cAddr= 0x60, HwPwm * pwm = nullptr, I2cMultiplexer::Channel muxChannel=I2cMultiplexer::Channel::ALL_OFF);
  protected:

  // enum class MCT8329aRegDefaultValues : uint32_t
  // {
  //     ISD_CONFIG               = 0x4D404D02,                  
  //     MOTOR_STARTUP1           = 0x631165B7,
  //     MOTOR_STARTUP2           = 0x532D3295,
  //     CLOSED_LOOP1             = 0x0921E600,
  //     CLOSED_LOOP2             = 0x00000028,
  //     CLOSED_LOOP3             = 0x34C92000,
  //     CLOSED_LOOP4             = 0x001AC953,
  //     CONST_SPEED              = 0x30010000,
  //     CONST_PWR                = 0x06680000,
  //     DEG_TWO_PH_PROFILE       = 0x24DB7200,
  //     DEG_THREE_PH_PROFILE     = 0x48DB6946,
  //     REF_PROFILES1            = 0x032184A6,
  //     REF_PROFILES2            = 0x34C80AFC,
  //     REF_PROFILES3            = 0x4787D70C,
  //     REF_PROFILES4            = 0x000C9932,
  //     REF_PROFILES5            = 0x1F6BF200,
  //     REF_PROFILES6            = 0x00708000,
  //     // ALGO_CTRL1               = 0x8A500000,
  //     ALGO_CTRL1               = 0x00000000,
  //     // DEVICE_CTRL              = 0x00008000 & 0x80FF,//clear speed,
  //     DEVICE_CTRL              = 0x00000000, // clear i2c speed control override
  //     FAULT_CONFIG1            = 0x71783620,
  //     FAULT_CONFIG2            = 0x71000000,
  //     GATE_DRIVER_FAULT_STATUS = 0x00000000,
  //     CONTROLLER_FAULT_STATUS  = 0x00000000,
  //     GD_CONFIG1               = 0x000600FF, // was FC for CSA gain
  //     GD_CONFIG2               = 0x00000000,
  //     // PIN_CONFIG1              = 0x20600044,//i2c speed mode
  //     PIN_CONFIG1              = 0x20600042, //pwm speed mode
  //     // PIN_CONFIG2              = 0x3E0020AA,
  //     PIN_CONFIG2              = 0x3E1020AA,//address 0x61
  //     DEVICE_CONFIG            = 0x27100808,
  //     SYS_STATUS1              = 0x01E40000,
  //     SYS_STATUS2              = 0x60010000,
  //     SYS_STATUS3              = 0x00000000,
  // };
  // device_ctrl &= (0x80FF);      //clear bits 16-30
  // device_ctrl |= (speed << 16); //set bits 16-30
    enum class MCT8329aRegDefaultValues : uint32_t
    {
        ISD_CONFIG               = 0x4D404D02,
        MOTOR_STARTUP1           = 0x640565B4,
        MOTOR_STARTUP2           = 0x208C3280,
        CLOSED_LOOP1             = 0x0B1DE600, // 0x0B000000 = CL_ACC of 10V/s 0x001D0000 CL_DEC of 5V/s 
        CLOSED_LOOP2             = 0x0000000C,
        CLOSED_LOOP3             = 0x34C92000,
        CLOSED_LOOP4             = 0x001AC953,
        CONST_SPEED              = 0x300100A0,
        CONST_PWR                = 0x06680000,
        DEG_TWO_PH_PROFILE       = 0x24DB7200,
        DEG_THREE_PH_PROFILE     = 0x48DB6946,
        REF_PROFILES1            = 0x032184A6,
        REF_PROFILES2            = 0x34C80AFC,
        REF_PROFILES3            = 0x4787D70C,
        REF_PROFILES4            = 0x000C9932,
        REF_PROFILES5            = 0x1F6BF200,
        REF_PROFILES6            = 0x00708000,
        ALGO_CTRL1               = 0x00000000,
        DEVICE_CTRL              = 0x00000000,
        FAULT_CONFIG1            = 0x71783620,
        FAULT_CONFIG2            = 0x71000000,
        GATE_DRIVER_FAULT_STATUS = 0x00000000,
        CONTROLLER_FAULT_STATUS  = 0x00000000,
        GD_CONFIG1               = 0x000600FD, // bits 0 and 1 are CSA gain 
        GD_CONFIG2               = 0x00000000,
        PIN_CONFIG1              = 0x20600042,
        PIN_CONFIG2              = 0x3E1020AA,
        DEVICE_CONFIG            = 0x27100808, //0x800 enables sleep mode
        SYS_STATUS1              = 0x01EA0000,
        SYS_STATUS2              = 0x60010000,
        SYS_STATUS3              = 0x00000000,
    };

    uint32_t const  MinSpeedPct10x        {200};
    //!TODO: making Bodine Motor max speed at 600, this can be changed using setMaxSpeedPct10x
    
    uint32_t const  MaxSpeedPct10x        {600};
    uint32_t const  ClampDutyCyclePct10x  {1000};
  
};
//
class CoolerMotor : public MCT8329a_BldcDriver {
  public:
    CoolerMotor(const char * name, I2CBus * I2C_bus_handle, PinList controlPins, uint16_t i2cAddr= 0x60,HwPwm * pwm = nullptr, I2cMultiplexer::Channel muxChannel=I2cMultiplexer::Channel::ALL_OFF);

  protected:

    enum class MCT8329aRegDefaultValues : uint32_t
    {
        ISD_CONFIG               = 0x4D404D02,
        MOTOR_STARTUP1           = 0x640565B4,
        MOTOR_STARTUP2           = 0x208C3280,
        CLOSED_LOOP1             = 0x0721E600, // 0x07000000 = CL_ACC of 1V/s
        CLOSED_LOOP2             = 0x0000000C,
        CLOSED_LOOP3             = 0x34C92000,
        CLOSED_LOOP4             = 0x001AC953,
        CONST_SPEED              = 0x300100A0,
        CONST_PWR                = 0x06680000,
        DEG_TWO_PH_PROFILE       = 0x24DB7200,
        DEG_THREE_PH_PROFILE     = 0x48DB6946,
        REF_PROFILES1            = 0x032184A6,
        REF_PROFILES2            = 0x34C80AFC,
        REF_PROFILES3            = 0x4787D70C,
        REF_PROFILES4            = 0x000C9932,
        REF_PROFILES5            = 0x1F6BF200,
        REF_PROFILES6            = 0x00708000,
        ALGO_CTRL1               = 0x00000000,
        DEVICE_CTRL              = 0x00000000,
        FAULT_CONFIG1            = 0x71783622,// changed to apply 1 second delay between retries
        FAULT_CONFIG2            = 0x71000280,// changed to apply retry limit
        GATE_DRIVER_FAULT_STATUS = 0x00000000,
        CONTROLLER_FAULT_STATUS  = 0x00000000,
        GD_CONFIG1               = 0x000600FD, // bits 0 and 1 are CSA gain 
        GD_CONFIG2               = 0x00000000,
        PIN_CONFIG1              = 0x20600042,
        PIN_CONFIG2              = 0x3E0020AA,
        DEVICE_CONFIG            = 0x27100808, //0x800 enables sleep mode
        SYS_STATUS1              = 0x01EA0000,
        SYS_STATUS2              = 0x60010000,
        SYS_STATUS3              = 0x00000000,
    };

    uint32_t const  MinSpeedPct10x        {300};
    uint32_t const  MaxSpeedPct10x        {800};
    uint32_t const  ClampDutyCyclePct10x  {595};

}; 

class MCT8329a_internalEventManager : public EventManager {
public:
  enum class Event : uint8_t {
    NO_EVENT,
    MOTOR_TIMEOUT,
    MOTOR_STABLE,
    MOTOR_SLEEP_TIMEOUT,
    MOTOR_WAKE_TIMEOUT,
    CHECK_MOTOR_STATUS,
    START_MOTOR_COMMAND,
    MOTOR_DIED,
    CHIP_FROZE
  };
  //necessary declaration because of
  //MCT8329a_internalEventManager::Event
  //namespace
  Event getEvent();
  bool emitEvent(Event eventToEmit);

  MCT8329a_internalEventManager(){};
  MCT8329a_internalEventManager(RingBuffer * queue) : EventManager(queue) {};
};

// Define SmartTimer subclass that uses MCT8329a internal Events List
class MCT8329a_internalTimer : public SmartTimer {
public:
    MCT8329a_internalTimer(EventManager * eventManager ) : SmartTimer(eventManager){}

    void init(uint32_t interval, MCT8329a_internalEventManager::Event eventToEmit, uint32_t curTime,  bool one_shot=true) {
      m_lastTime = curTime;
      m_interval = interval;
      _eventToEmit = static_cast<uint8_t>(eventToEmit);
      // m_callback = callback;
      m_one_shot = one_shot;
      m_enabled = true;
    } 
};


class MCT8329a_StateMachine : public SubStateMachine {
public:
    enum class State {
        ENTRY,
        WAITING_FOR_STABLE_MOTOR,
        RESET_CHIP,
        MOTOR_STABLE,
        EXIT
    };

    MCT8329a_StateMachine(const char * name, MCT8329a_BldcDriver * motor, int idleSpeed, EventID startupFailureAlarm, EventID runtimeFailureAlarm ) : 
    _nameStr(name), 
    _idleTargetSpeed(idleSpeed),
    _startupFailureAlarm(startupFailureAlarm),
    _runtimeFailureAlarm(runtimeFailureAlarm)
    {
      _currentState = State::ENTRY;
      _nextState = _currentState;
      _motor = motor;
    };

    void run(EventManager::Event event, uint32_t curTime) override;  
    
    bool verifyMotorRegisters();

    bool motorRunningAndStable(){
      return _currentState == State::MOTOR_STABLE;
    }

   
    void startMotorInIdle();

    void resetStateMachine();

    void resetDriverChip();

    void setAdditionalChipFreezeConditions(std::function<bool()> additionalChipFreezeConditions){
      _additionalChipFreezeConditions = additionalChipFreezeConditions;
    }; 

    void resetAdditionalFreezeConditions(){
     _additionalChipFreezeConditions = []() -> bool {return true;};
    };

private:
    // uint32_t (*_millis)();
    std::function<bool()> _additionalChipFreezeConditions = []()->bool {return true;};
    char const * _nameStr {"placeholder"};
    uint32_t _motorRetryCount {0};
    uint32_t _maxMotorRetries {2};
    MCT8329a_BldcDriver * _motor;
    
    bool stateEntry {true};
    State _currentState;
    State _nextState;
    
   
    int     _idleTargetSpeed {1};
    int     _lastSetSpeed {1};
    EventID _startupFailureAlarm;
    EventID _runtimeFailureAlarm;
    EventID _chipFailureAlarm;
    MCT8329a_internalEventManager _internalEventManager = MCT8329a_internalEventManager(&_internalRingBuffer);
  
    // SmartTimer _timer1 = SmartTimer(&_externalEventManager);

    static const uint32_t NUM_TIMERS {2};
    MCT8329a_internalTimer _internalTimerList[NUM_TIMERS] {
      MCT8329a_internalTimer(&_internalEventManager),
      MCT8329a_internalTimer(&_internalEventManager)
    };

    enum class ResetReason : uint8_t
    {
      UNKNOWN,
      INTERLOCK,
      CHIP_FREEZE,
      MOTOR_DIED,
      STABLE_TIMEOUT,
      CHIP_FAULT_STATE,


      NUM_RESET_REASONS
    };
    const char * _resetReasonString[static_cast<size_t>(ResetReason::NUM_RESET_REASONS)] =
    {
      "UNKNOWN",
      "INTERLOCK",
      "CHIP_FREEZE",
      "MOTOR_DIED",
      "STABLE_TIMEOUT",
      "CHIP_FAULT_STATE",
    };

    ResetReason _resetReason = ResetReason::UNKNOWN;

};



#endif // MOTOR_MCT8329a_H
