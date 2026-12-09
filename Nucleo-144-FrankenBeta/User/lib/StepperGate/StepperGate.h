
#pragma once


#include "Motor-DRV8462.h"
#include "StateMachineEvent.h"
#include "systemMonitor.h"
#include "constants.h"


// class StepperGate : public BeanGate {

class StepperGate {
  public:

    enum TYPE {
      SR1_BOARD_REV_1,
      UNKNOWN,
    };

    enum COMMAND {
      INIT,
      OPEN,
      OPEN_FAST,
      CLOSE,
      OPEN_UNCONDITIONAL,
      CLOSE_UNCONDITIONAL,
      STOP
    };


    enum class GateState {
      OPEN,
      CLOSED,
      OPENING,
      CLOSING,
      UNKNOWN
    };
    // StepperGate(TYPE);                                                  // UNKNOWN

    StepperGate(DRV8462_StepperDriver * motor_driver) : _motor_driver(motor_driver){};

    // StepperGate(DRV8462_StepperDriver * motor_driver,
    //             DRV8462StepMode  stepMode,        
    //             float            speedTarget,        
    //             float            accelTarget,        
    //             float            currentLimitTarget, 
    //             long             travelDistance     
    //             ):_stepMode(stepMode), _openSpeedTarget(speedTarget), _accelTarget(accelTarget), _currentLimitTarget(currentLimitTarget){};

    ~StepperGate() {};


    bool execOK(const StepperGate::COMMAND);
    // BeanGate::Status status() ;
    // char statusChar(){ return BeanGate::gateStatusChar(this->status()); };
    void pollTask();
    // void coolTick(int coolTick){ _coolTick = coolTick; };
    // void roastDuration( int roastDuration){ _actualRoastDuration = roastDuration; };
    
    virtual bool runMotor();

    bool doneMoving();
    // SelfTestStatus runBIST( Status stCmd, char *msgBuffer, int bufferLen );
    
    void goToPosition(long position);
   
    long getPosition(){
      return _motor_driver->getCurrentPositionInSteps();
    };

    void setHoldingMode(bool hold){
      _holdMotor = hold;
    }
   
    void overrideCurrentPctSetting(float pct){
      _motor_driver->setCurrentPercent(pct);  
    };

    void setSpeed(float newSpeedInStepsPerSecond){
      _openSpeedTarget = newSpeedInStepsPerSecond;
      _motor_driver->setSpeedInStepsPerSecond(_openSpeedTarget);
    }

    void setOpenSpeed(float newOpenSpeedInStepsPerSecond)
    {
      _openSpeedTarget = newOpenSpeedInStepsPerSecond;
    }

    void setCloseSpeed(float newCloseSpeedInStepsPerSecond)
    {
      _closeSpeedTarget = newCloseSpeedInStepsPerSecond;
    }

    void setCurrentLimit(float newCurrentLimitTarget)
    {
      _currentLimitTarget = newCurrentLimitTarget;
      _motor_driver->setCurrentPercent(_currentLimitTarget);
    }

    void setOpenTravelDistance(long newTravelDistance)
    {
      _openTravelDistance = newTravelDistance;
    }
    void setCloseTravelDistance(long newTravelDistance)
    {
      _closeTravelDistance = newTravelDistance;
    }

    long getOpenTravelDistance()
    {
      return _openTravelDistance;
    }

    long getCloseTravelDistance()
    {
      return _closeTravelDistance;
    }

    void sleep(){
      _motor_driver->chip_sleep();   
    }
   
    void wake(){
      _motor_driver->chip_wake(); 
    }
    
    GateState getState(){
      return _state;
    }

    void setAccelTarget(float accelTarget)
    {
      _accelTarget = accelTarget;
      _motor_driver->setAccelerationInStepsPerSecondPerSecond(_accelTarget);
    }
   
    void faultTest(EventID alarmName);

    void setState( GateState state ){
      _state = state;
    }
    // _opening and _closing are legacy status checks needed for roast ready
    bool          opening(){ return ( _state == GateState::OPEN   || _state == GateState::OPENING ); };
    bool          closing(){ return ( _state == GateState::CLOSED || _state == GateState::CLOSING ); };

  protected:
 
    DRV8462_StepperDriver * _motor_driver;

    GateState _state { GateState::UNKNOWN };
   
    bool  _motorHot  {false};
    bool  _holdMotor {false};
    bool  _motorHolding {false};

    DRV8462StepMode  _stepMode            ;
    float            _openSpeedTarget     ;
    float            _openFastSpeedTarget {100};
    float            _closeSpeedTarget    ;
    float            _accelTarget         ;
    float            _currentLimitTarget  ;
    float            _holdCurrent          {10.0};
    float            _openPosHoldCurrent   {10.0};
    float            _closedPosHoldCurrent {10.0};
    long             _openTravelDistance    {0};
    long             _closeTravelDistance   {0};



    void          _init(), _open(), _close();
    virtual void  _stop();
    TYPE          _type = StepperGate::SR1_BOARD_REV_1;

    // DelayTimer   _pollTimer;

    // const uint32_t      _beanDropActionMaxTime = (3 * 1000 * 1000);
    // const int           _openTick  = Constants::StepperGateOpenTimeUpS(Config::id());
    // const int           _closeTick = Constants::StepperGateOpenTimeUpS(Config::id());
    // void runAST( );
};

class BeanLoadStepperGate: public StepperGate {
  public:
    BeanLoadStepperGate(DRV8462_StepperDriver * motor_driver) : StepperGate(motor_driver){
       _stepMode           = DRV8462StepMode::MicroStep8;
       _openSpeedTarget    = 800.0;
       _closeSpeedTarget   = _openSpeedTarget;
       _openFastSpeedTarget= _openSpeedTarget;
       _accelTarget        = 1600.0;
       _currentLimitTarget = 100;
      _openTravelDistance = _closeTravelDistance = 500;

    };
};

class BeanSlideStepperGate: public StepperGate {
  public:
    BeanSlideStepperGate(DRV8462_StepperDriver * motor_driver) : StepperGate(motor_driver){
      _stepMode           = DRV8462StepMode::MicroStep4;
      _openSpeedTarget    = 6000;
      _closeSpeedTarget   = 6000;
      _openFastSpeedTarget= 6000;
      _accelTarget        = 20000;
      // DRV8462DDWR full scale is 5 A. 56% is 2.0 A RMS, under the 17HS24-2104D 2.1 A rating.
      _currentLimitTarget = 56;
      _openTravelDistance = _closeTravelDistance = static_cast<long>(Constants::beanSlideFullStepsCount(Config::id()) * stepModeDivisor(_stepMode) * Constants::beanSlidePercentOverstep(Config::id()));
  };
};

class BluExitStepperGate: public StepperGate {
  public:
    static constexpr float travelMilliMeters {146.0f};
    static constexpr uint32_t reversePause_us {5u * 1000u * 1000u};

    BluExitStepperGate(DRV8462_StepperDriver * motor_driver) : StepperGate(motor_driver){
      _stepMode           = DRV8462StepMode::MicroStep4;
      _openSpeedTarget    = 6000;
      _closeSpeedTarget   = 6000;
      _openFastSpeedTarget= 6000;
      _accelTarget        = 20000;
      _currentLimitTarget = 56;
      // Lead screw holds position. No idle holding current.
      _holdMotor = false;
      _holdCurrent = 0.0f;
      _openPosHoldCurrent = 0.0f;
      _closedPosHoldCurrent = 0.0f;
      // 1:1 direct drive. 200 full steps/rev at 1/4 microstep, no gearbox.
      if (_motor_driver) {
        _motor_driver->setStepsPerRevolution(
          Constants::beanSlideMotorStepsPerRevolution * stepModeDivisor(_stepMode));
      }
      _openTravelDistance = _closeTravelDistance = static_cast<long>(
        (travelMilliMeters / Constants::leadScrewPitchMilliMeters(Config::id()))
        * Constants::beanSlideMotorStepsPerRevolution
        * stepModeDivisor(_stepMode));
    };

    void startExitCycle(){
      if (!_motor_driver) {
        return;
      }
      _shakePhase = ShakePhase::Idle;
      _manualPhase = ManualPhase::Idle;
      _manualRequest = ManualRequest::None;
      _exitPhase = ExitPhase::Out;

      // Step 0 is closed. A negative count means the tray is already opening
      // or open. Zeroing there would command a second full stroke.
      if (_motor_driver->getCurrentPositionInSteps() < 0) {
        _motor_driver->chip_wake();
        _motor_driver->setSpeedInStepsPerSecond(_openSpeedTarget);
        _motor_driver->setAccelerationInStepsPerSecondPerSecond(_accelTarget);
        _motor_driver->setCurrentPercent(_currentLimitTarget);
        _motor_driver->enableDriver();
        _motor_driver->setTargetPositionInSteps(-_openTravelDistance);
        _motor_driver->processMovement();
        _state = GateState::OPENING;
        return;
      }

      _state = GateState::UNKNOWN;
      this->execOK(OPEN);
    }

    // Open half a motor turn and close back to the start, levelShakeCycles times.
    // Open is the exit direction, -1/2 shaft turn.
    void startLevelShake(){
      if (!_motor_driver || _exitPhase != ExitPhase::Idle || _shakePhase != ShakePhase::Idle
          || _manualPhase != ManualPhase::Idle) {
        return;
      }
      _levelShakeHalfTurnSteps = levelShakeHalfTurnSteps();
      if (_levelShakeHalfTurnSteps <= 0) {
        return;
      }
      _shakesRemaining = levelShakeCycles;
      _shakePhase = ShakePhase::Out;
      // Keep the current step count. Step 0 stays the closed position for BTO/BTC.
      _shakeOriginSteps = _motor_driver->getCurrentPositionInSteps();
      commandLevelShakeTarget(_shakeOriginSteps - _levelShakeHalfTurnSteps);
    }

    bool levelShakeActive() const {
      return _shakePhase != ShakePhase::Idle;
    }

    bool exitCycleActive() const {
      return _exitPhase != ExitPhase::Idle;
    }

    // Owns the motor while a level shake is running. Returns true until the last close finishes.
    bool pollLevelShake(){
      if (_shakePhase == ShakePhase::Idle || !_motor_driver) {
        return false;
      }
      if (!_motor_driver->motionComplete()) {
        return true;
      }

      switch (_shakePhase) {
        case ShakePhase::Out:
          _shakePhase = ShakePhase::Back;
          commandLevelShakeTarget(_shakeOriginSteps);
          break;
        case ShakePhase::Back:
          _shakesRemaining--;
          if (_shakesRemaining > 0) {
            _shakePhase = ShakePhase::Out;
            commandLevelShakeTarget(_shakeOriginSteps - _levelShakeHalfTurnSteps);
          } else {
            _motor_driver->disableDriver();
            _state = GateState::CLOSED;
            _shakePhase = ShakePhase::Idle;
          }
          break;
        default:
          break;
      }

      return _shakePhase != ShakePhase::Idle;
    }

    // Owns the motor while an exit cycle is running. Out, then a 5s pause, then back to the start.
    bool pollExitCycle(){
      if (_exitPhase == ExitPhase::Idle || !_motor_driver) {
        return false;
      }

      switch (_exitPhase) {
        case ExitPhase::Out:
          if (_motor_driver->motionComplete()) {
            _motor_driver->disableDriver();
            _state = GateState::OPEN;
            _pauseStartUs = _motor_driver->getMicros();
            _exitPhase = ExitPhase::Pause;
          }
          break;
        case ExitPhase::Pause:
          if (_motor_driver->getMicros() - _pauseStartUs >= reversePause_us) {
            _motor_driver->setSpeedInStepsPerSecond(_closeSpeedTarget);
            _motor_driver->setCurrentPercent(_currentLimitTarget);
            _motor_driver->enableDriver();
            _motor_driver->setTargetPositionInSteps(0);
            _state = GateState::CLOSING;
            _exitPhase = ExitPhase::Back;
          }
          break;
        case ExitPhase::Back:
          if (_motor_driver->motionComplete()) {
            _motor_driver->disableDriver();
            _state = GateState::CLOSED;
            _exitPhase = ExitPhase::Idle;
          }
          break;
        default:
          break;
      }

      return _exitPhase != ExitPhase::Idle;
    }

    void requestManualOpen(){
      _manualRequest = ManualRequest::Open;
    }

    void requestManualClose(){
      _manualRequest = ManualRequest::Close;
    }

    bool manualRequestPending() const {
      return _manualRequest != ManualRequest::None;
    }

    bool manualOpenRequested() const {
      return _manualRequest == ManualRequest::Open;
    }

    void clearManualRequest(){
      _manualRequest = ManualRequest::None;
    }

    void releaseManualMove(){
      _manualRequest = ManualRequest::None;
      _manualPhase = ManualPhase::Idle;
    }

    bool manualMoveActive() const {
      return _manualPhase != ManualPhase::Idle;
    }

    // Step 0 is closed. Open travels to -_openTravelDistance, the same target as exit.
    void startRequestedManualMove(){
      ManualRequest request = _manualRequest;
      _manualRequest = ManualRequest::None;
      if (!_motor_driver || request == ManualRequest::None) {
        return;
      }
      if (request == ManualRequest::Close) {
        commandManualTarget(0, ManualPhase::Closing);
      } else {
        commandManualTarget(-_openTravelDistance, ManualPhase::Opening);
      }
    }

    // Returns true while a manual open is in progress or held, or a close is still moving.
    // After open, keep this phase so the present switch cannot steal the motor.
    // The driver is disabled; the lead screw holds position.
    bool pollManualMove(){
      if (_manualPhase == ManualPhase::Idle || !_motor_driver) {
        return false;
      }
      if (_manualPhase == ManualPhase::HoldingOpen) {
        return true;
      }
      if (!_motor_driver->motionComplete()) {
        return true;
      }

      if (_manualPhase == ManualPhase::Opening) {
        _motor_driver->disableDriver();
        _state = GateState::OPEN;
        _manualPhase = ManualPhase::HoldingOpen;
        return true;
      }

      _motor_driver->disableDriver();
      _state = GateState::CLOSED;
      _manualPhase = ManualPhase::Idle;
      return false;
    }

  private:
    enum class ExitPhase {
      Idle,
      Out,
      Pause,
      Back
    };

    ExitPhase _exitPhase { ExitPhase::Idle };
    uint32_t  _pauseStartUs {0};

    enum class ManualRequest {
      None,
      Open,
      Close
    };

    enum class ManualPhase {
      Idle,
      Opening,
      Closing,
      HoldingOpen
    };

    void commandManualTarget(long targetSteps, ManualPhase phase){
      _motor_driver->chip_wake();
      _motor_driver->setSpeedInStepsPerSecond(
        phase == ManualPhase::Closing ? _closeSpeedTarget : _openSpeedTarget);
      _motor_driver->setAccelerationInStepsPerSecondPerSecond(_accelTarget);
      _motor_driver->setCurrentPercent(_currentLimitTarget);
      _motor_driver->setTargetPositionInSteps(targetSteps);
      _motor_driver->enableDriver();
      _motor_driver->processMovement();
      _state = (phase == ManualPhase::Closing) ? GateState::CLOSING : GateState::OPENING;
      _manualPhase = phase;
    }

    ManualRequest _manualRequest { ManualRequest::None };
    ManualPhase   _manualPhase   { ManualPhase::Idle };

    // Half a motor revolution each way. 1:1 drive, so this is half of one shaft turn.
    static constexpr int levelShakeCycles {4};

    enum class ShakePhase {
      Idle,
      Out,
      Back
    };

    long levelShakeHalfTurnSteps() const {
      return static_cast<long>(Constants::beanSlideMotorStepsPerRevolution)
           * static_cast<long>(stepModeDivisor(_stepMode))
           / 2;
    }

    void commandLevelShakeTarget(long targetSteps){
      _motor_driver->chip_wake();
      // The half turn is shorter than the distance needed to reach the speed cap,
      // so duration follows 1/sqrt(acceleration). 4x acceleration halves the time.
      _motor_driver->setSpeedInStepsPerSecond(_openSpeedTarget + 100.0f);
      _motor_driver->setAccelerationInStepsPerSecondPerSecond(_accelTarget * 4.0f);
      _motor_driver->setTargetPositionInSteps(targetSteps);
      _motor_driver->setCurrentPercent(_currentLimitTarget);
      _motor_driver->enableDriver();
      _motor_driver->processMovement();
      _state = (_shakePhase == ShakePhase::Back) ? GateState::CLOSING : GateState::OPENING;
    }

    ShakePhase _shakePhase { ShakePhase::Idle };
    int        _shakesRemaining {0};
    long       _shakeOriginSteps {0};
    long       _levelShakeHalfTurnSteps {0};
};

class HeaterBypassStepperGate: public StepperGate {
  public:
    HeaterBypassStepperGate(DRV8462_StepperDriver * motor_driver) : StepperGate(motor_driver){
      _stepMode           = DRV8462StepMode::MicroStep32;
      _openSpeedTarget    = 200.0 * 2 * 2 ;
      _closeSpeedTarget   = _openSpeedTarget;
      _openFastSpeedTarget= _openSpeedTarget;
      _accelTarget        = 1600.0;
      // DRV8462DDWR full scale is 5 A. 42% is 1.5 A RMS.
      _currentLimitTarget = 42.0;
      _openTravelDistance = _closeTravelDistance = (-257 * 2 * 2);

      _holdMotor = true;
      _holdCurrent          = _currentLimitTarget;
      _openPosHoldCurrent   = _currentLimitTarget;
      _closedPosHoldCurrent = _currentLimitTarget;

      _motor_driver->setAccelerationEnabled(false);
  };

};

