#pragma once

#include "opto.h"
#include "options.h"
#include "beanGate.h"
#include "switch.h"
#include "bypass.h"
#include "StepperGate.h"

class BeanLoad : public BeanGate{
  public:

   enum TYPE {
      V1_ALLPROE                = Constants::BL_V1_ALLPROE,
      V2_ALL_MOTION_EZ23        = Constants::BL_V2_ALL_MOTION_EZ23,
      V3_ALL_MOTION_EZ17        = Constants::BL_V3_ALL_MOTION_EZ17,
      V4_PNEUMATIC              = Constants::BL_V4_PNEUMATIC,
      V5_PNEUMATIC_R            = Constants::BL_V5_PNEUMATIC_R,
      V6_PYRA_STEPPER           = Constants::BL_V6_PYRA_STEPPER,
      V7_SR1_MAIN_BOARD_STEPPER = Constants::BL_V7_SR1_MAIN_BOARD_STEPPER,
      UNKNOWN,

    };

    enum class HopperStatus {
      EMPTY,
      FULL,
      UNKNOWN
    };

    BeanLoad(
        TYPE const, 
        Switch * const permanentElectromagnet,  
        DigitalOutput * const openMain,
        Opto * const hopperPresent, 
        bool   const hopperPresentState, 
        Opto * const openSensor,
        Opto * const closedSensor
      );

    BeanLoad(
        TYPE const, 
        DigitalOutput * const openMain
      );

    BeanLoad(
        TYPE const
      );

    BeanLoad( BeanLoadStepperGate * beanLoadStepperGate) : _beanLoadStepperGate(beanLoadStepperGate) {
      _type = V7_SR1_MAIN_BOARD_STEPPER;
    };

    ~BeanLoad();

    //Setters
    bool execOK(const BeanGate::COMMAND);
    void beansConfirmedInHopper( bool const val )
    {
      if ( val ){
        _hopperStatus = HopperStatus::FULL;
      }
      else {
        _hopperStatus = HopperStatus::EMPTY;
      }
    }

    //Getters
    bool hopperPresent();
    BeanGate::Status status();
    char statusChar();
    
  
    void setBeanHopperStatusUnknown( bool const val ){
      if ( val ){ 
        _hopperStatus = HopperStatus::UNKNOWN;
      }
    }
  
    bool beanHopperStatusUnknown(){
      return _hopperStatus == HopperStatus::UNKNOWN ; 
    }
    
    uint8_t getHopperStatus(){
      return static_cast<uint8_t>(_hopperStatus);
    }

    bool beansConfirmedInHopper()
    {
      if( g_options->requireBeanConfirmation() ){
        return _hopperStatus == HopperStatus::FULL;
      }else{
        // We always have confirmed beans if feature not enabled
        _hopperStatus = HopperStatus::FULL;
        return true;
      }
    }

    char hopperLoadedStatusChar(){
      switch ( _hopperStatus ){
        case HopperStatus::FULL:
          return 'F';
        case HopperStatus::EMPTY:
          return 'E';
        case HopperStatus::UNKNOWN:
        default:
          return '?';
      }
    }
 
    void checkCloseInit(const uint16_t tick);
    void checkClose(const uint16_t tick);

    void pollTask();

    SelfTestStatus runBIST( Status stCmd, char *msgBuffer, int bufferLen );
  
    // runMotor and doneMoving are just for the new beanLoadStepperGate object
    bool runMotor(){
      //must call every iteration of main loop for responsive speed and acceleration control
      if (_beanLoadStepperGate){
        return _beanLoadStepperGate->runMotor();
      } 
      else return false;
    };

    bool doneMoving(){
      if (_beanLoadStepperGate){
        return _beanLoadStepperGate->doneMoving();
      } 
      else return true;
    };

  private:
    TYPE _type;
    Switch        *_permanentElectromagnet      {nullptr};
    DigitalOutput *_openMain                    {nullptr};
    Opto          *_hopperPresent               {nullptr};
    bool          _hopperPresentState           {false};
    Opto          *_openSensor                  {nullptr};
    Opto          *_closedSensor                {nullptr};
    Bypass        *_bypass                      {nullptr};
    bool          _setToOpen                    {false};
 
    // if using SR1, hold alternate object for device control
    BeanLoadStepperGate * _beanLoadStepperGate  {nullptr};

    // Shop roaster bean-load trigger (PC4): driven high from reset
    // (BeanLoadTriggerHoldHigh) and held high here. Pulled low only
    // when a bean-load OPEN command succeeds, regardless of caller
    // (automated roast sequence or manual test command). Released in
    // pollTask() after a minimum of one full poll period (>=1s) has
    // elapsed, since pollTask only runs at ~1Hz.
    DigitalOutput * _beanLoadTriggerPin         {new DigitalOutput(GPIO::PC4, true, true)};
    bool            _beanLoadTriggerPulseActive     {false};
    uint32_t        _beanLoadTriggerPulseStartTime  {0};

    uint16_t      _closeTick;
    int           _closeTries;

    HopperStatus  _hopperStatus                 { HopperStatus::UNKNOWN };
    bool          _beanStatusUnknown            {true};
    bool          _beansConfirmedInHopper       {false};
    bool          _lastKnownPresenceState       {false};

    static const int  _maxTicks             = 10000;
    static const int  _closeDurationTicks   = 7;
    static const int  _openDurationTicks    = 4;
    static const int  _maxCloseTries        = 1;

    int               _openTick;

    static const bool   _v4openSensorState    = false;
    bool _v4openAsserted()
    {
      if( _openSensor )
      {
        return (_openSensor->state() == DigitalInput::HIGH) == _v4openSensorState;
      }
      else
      { return _setToOpen;
      }
    };
    static const bool   _v4closedSensorState  = false;
    bool _v4closeAsserted()
    {
      if( _closedSensor )
      {
        return (_closedSensor->state() == DigitalInput::HIGH) == _v4closedSensorState;
      }
      else
      {
        return not _setToOpen;
      }
    };

    static const int    _v4startDelay     {  2 };
    static const int    _v4magnetOnTime   {  1 };
    static const int    _v4closeDelay     {  5 };

    const char          *_valveNameStr    { "" };

    bool rawHopperPresent();

    const uint32_t      _beanLoadActionMaxTime = (3 * 1000 * 1000);
    void runAST( );

};



