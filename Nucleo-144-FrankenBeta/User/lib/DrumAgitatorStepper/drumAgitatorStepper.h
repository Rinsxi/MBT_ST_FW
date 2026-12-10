// ---------------------------------------------------------------------------
// drumAgitatorStepper.h
//
//
// Author: Pierre Baudin
// Created: 2024-02-08
// ---------------------------------------------------------------------------
//
#pragma once 

#include "Motor-DRV8711.h"
#include "motorSimple.h"

class DrumAgitatorStepper : public MotorSimple {

public:

  enum class ISense {
    R_30_mOhm,
    R_100_mOhm
  };

  enum class PowerMode {
    HIGH,
    LOW
  };


  enum class StallState : uint8_t
  {
    NONE,
    INIT,
    LOW_POWER,
    ELEVATED_POWER,
    HIGH_POWER,
    REVERSE_HIGH_POWER,
    SHUTDOWN,
    NUM_OF_STATES
  };

  DrumAgitatorStepper( DRV8711_StepperDriver * motor_driver , ISense resistorVal, uint32_t timerBasePeriod);
  Status initialize() override;

  Status setState(const State state, const int speed = 0 ) override;
  Status setSpeed(const int speed) override;

  Status setState(const State state, const bool log , const int speed = 0) override;
  Status setSpeed(const int speed, const bool log) override;

  Status setDirection( const State direction, const bool log) override;
  Status setDirection( const State direction) override;

  Status setStallThreshold(uint8_t threshold);
  uint8_t getStallThreshold() const { return _stallThreshold; };
  Status setCurrentPercent(float percent);
  float getCurrentPercent() const { return _currentPercent; };

  void selfTest() override;

  void pollTask() override;

  void checkErrorStates();
  bool motorActive(void);

protected: 
  char * const _name  {"DrmAg8711"};

private:
  ISense _rVal {ISense::R_30_mOhm};
  uint32_t _stallFreeCycles {0};
  uint32_t _stallRecoveryCount {0};
  State    _motorState {State::Off};

  PowerMode _powerMode {PowerMode::LOW};

  DRV8711_StepperDriver * _motor_driver {nullptr};

  DRV8711StepMode _stepMode       { DRV8711StepMode::MicroStep128 };

  
  /* NEMA 23, 2.0 A maximum. DRV8711 IFS = 2.75 * TORQUE / (256 * ISGAIN * R).
     30 mΩ, gain 40: 87% writes TORQUE 222 and chops at 1.99 A.
     100 mΩ, gain 10: 73% writes TORQUE 186 and chops at 2.00 A. */
  static constexpr uint16_t FAST_MAX_PWR_PRCNT = 87;
  static constexpr uint16_t FAST_MIN_PWR_PRCNT = 87;
  static constexpr uint16_t FAST_MAX_PWR_PRCNT_100_MOHM = 73;
  static constexpr uint16_t FAST_MIN_PWR_PRCNT_100_MOHM = 73;
  static constexpr uint16_t FAST_PWR_INCREMENT = 10;
  static constexpr uint8_t FAST_STALL_THRESHOLD = 31u;
  
  static constexpr uint16_t SLOW_MAX_PWR_PRCNT = 50;
  static constexpr uint16_t SLOW_MIN_PWR_PRCNT = 20;
  static constexpr uint16_t SLOW_PWR_INCREMENT = 5;
  static constexpr uint8_t SLOW_STALL_THRESHOLD = 20u;

  static constexpr uint16_t SLOWER_MAX_PWR_PRCNT = 24;
  static constexpr uint16_t SLOWER_MIN_PWR_PRCNT = 12;
  static constexpr uint16_t SLOWER_PWR_INCREMENT = 2;
  static constexpr uint8_t SLOWER_STALL_THRESHOLD = 8u;

  /* default to fast max power percentage */
  uint16_t _maxPowerPercentage = FAST_MAX_PWR_PRCNT;
  uint16_t _minPowerPercentage = FAST_MIN_PWR_PRCNT;
  uint16_t _powerIncrement = FAST_PWR_INCREMENT;
  float           _currentPercent { 87   };
  uint16_t        _fastMaxPwrPercent { FAST_MAX_PWR_PRCNT };
  uint16_t        _fastMinPwrPercent { FAST_MIN_PWR_PRCNT };
  uint16_t _newPowerPercent = 0;
  // target speed and acceleration no longer do anything now that stepping comes
  // from the pwm, they are left in here to prevent undefined behavior of the driver 
  // object
  const float           _targetSpeed    { 850  };
  const float           _targetAccel    { 850.0  };

  /* motor driver status flags */
  DRV8711StatusFlags _motDrvrStatus;
  uint16_t _latchedStatus = 0;
  static constexpr uint32_t LogUartBroadcastUs = (1000 * DelayTimer::One_msec());

  /* Stall State Machine Variables */
  static constexpr uint32_t ReverseTimeoutUs = (500 * DelayTimer::One_msec());
  static constexpr uint32_t HighPowerPeriodicTimeoutUs = (5000 * DelayTimer::One_msec());
  static constexpr uint32_t MaxReverseAttempts = 5;
  static constexpr uint32_t MaxExitStateCount = 5;
  static constexpr uint32_t MaxRecoveryCount = 4;
  static constexpr uint32_t MaxPossibleStallCount = 3;
  static constexpr uint32_t NormalMaxConfirmedStallCount = 4;
  static constexpr uint32_t SlowerMaxConfirmedStallCount = 0xFFFFFFFFu;
  static constexpr uint8_t HealingCounterCycleCount = 50;
  StallState _prevStallState = StallState::NONE;
  StallState _stallState = StallState::NONE;
  StallState _nextStallState = StallState::LOW_POWER;
  uint32_t _stateTimestamp = 0;
  uint8_t _exitStateCount = 0;
  uint8_t _possibleStallsCount = 0;
  uint8_t _healingCounter = 0;
  uint32_t _confirmedStallCount = 0;
  uint32_t _maxConfirmedStallCount = NormalMaxConfirmedStallCount;
  uint32_t _countSinceLastTs = 0;
  uint32_t _stateCycleCount = 0;
  uint32_t _highPowerTs = 0;
  uint32_t _timerBasePeriod = 0;
  uint8_t _stallThreshold = 31u;


  bool enteringStallState(void);
  void stallStateTransition(void);
  void resetStallState(void);
  RetStatus elevatePower(void);
  RetStatus lowerPower(void);
  RetStatus setForwardDirection(void);
  RetStatus setReverseDirection(void);
  RetStatus flipDirection(void);
  void stallStateMachine(void);
  void stallSMInit(void);
  void stallSMLowPower(void);
  void stallSMElevatedPower(void);
  void stallSMHighPower(void);
  void stallSMReverseHighPower(void);
  void stallSMShutdown(void);
  void setFastSpeed(void);
  void setSlowSpeed(void);
  void setSlowerSpeed(void);
  void moveMotor(void);


};




