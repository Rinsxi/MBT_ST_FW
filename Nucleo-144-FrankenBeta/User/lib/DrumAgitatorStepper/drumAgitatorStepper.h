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
#include "hwPwm.h"
#include "constants.h"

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

  DrumAgitatorStepper( DRV8711_StepperDriver * motor_driver , ISense resistorVal, HwPwm * stepPwm);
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

  void setMotorParams(uint16_t maxPowerPct, uint8_t stallThreshold, uint32_t period, uint16_t microstepDivisor);
  void setTargetPeriod(uint32_t period);

  static constexpr uint32_t RampStartPeriod = 36000;
  //!TODO: add this value to nvm read/write
  static uint32_t RampEndPeriod() {return Constants::drumAgitatorBarStopDefaultPeriod(Config::id());};
  static constexpr uint32_t RampStep        = 3500;

protected:
  char * const _name  {"DrmAg8711"};

private:
  ISense _rVal {ISense::R_30_mOhm};
  uint32_t _stallFreeCycles {0};
  uint32_t _stallRecoveryCount {0};
  State    _motorState {State::Off};

  PowerMode _powerMode {PowerMode::LOW};

  DRV8711_StepperDriver * _motor_driver {nullptr};
  HwPwm                 * _stepPwm      {nullptr};

  DRV8711StepMode _stepMode       { stepModeFromMicrostepDivisor(Constants::drumAgitatorBarStopDefaultMicrostep(Config::id())) };

  
  /* Hardcoded MOT 0 SDAP 50 0 8438 8 (maxPct stallThresh period microstep).
     Period and microstep come from drumAgitatorBarStopDefault* in constants.h. */
  static constexpr uint16_t FAST_MAX_PWR_PRCNT = 50;
  static constexpr uint16_t FAST_MIN_PWR_PRCNT = 50;
  static constexpr uint16_t FAST_PWR_INCREMENT = 10;
  static constexpr uint8_t FAST_STALL_THRESHOLD = 0u;
  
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
  float           _currentPercent { FAST_MAX_PWR_PRCNT   };
  uint16_t _newPowerPercent = 0;
  // target speed and acceleration no longer do anything now that stepping comes
  // from the pwm, they are left in here to prevent undefined behavior of the driver
  // object
  const float           _targetSpeed    { 850  };
  const float           _targetAccel    { 850.0  };

  /* Step frequency ramp */
  uint32_t _targetPeriod  {RampEndPeriod()};
  uint32_t _currentPeriod {RampStartPeriod};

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
  uint32_t _timerBasePeriod;
  uint8_t _stallThreshold = FAST_STALL_THRESHOLD;


  void _rampUpdate(void);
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
  static DRV8711StepMode stepModeFromMicrostepDivisor(uint16_t microstepDivisor);


};




