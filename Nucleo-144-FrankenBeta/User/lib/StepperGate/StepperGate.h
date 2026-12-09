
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
      _currentLimitTarget = 100;
      _openTravelDistance = _closeTravelDistance = static_cast<long>(Constants::beanSlideFullStepsCount(Config::id()) * stepModeDivisor(_stepMode) * Constants::beanSlidePercentOverstep(Config::id()));
  };
};

class HeaterBypassStepperGate: public StepperGate {
  public:
    HeaterBypassStepperGate(DRV8462_StepperDriver * motor_driver) : StepperGate(motor_driver){
      _stepMode           = DRV8462StepMode::MicroStep32;
      _openSpeedTarget    = 200.0 * 2 * 2 ;
      _closeSpeedTarget   = _openSpeedTarget;
      _openFastSpeedTarget= _openSpeedTarget;
      _accelTarget        = 1600.0;
      _currentLimitTarget = 50.0;
      _openTravelDistance = _closeTravelDistance = (-420 * 2 * 2);

      _holdMotor = true;
       
      //holding current overriden for separate open and close in parent bypass object
      _openPosHoldCurrent   = 50.0;
      _closedPosHoldCurrent = 50.0;
      // _holdCurrent = 40.0;

      _motor_driver->setAccelerationEnabled(false);
  };

};

