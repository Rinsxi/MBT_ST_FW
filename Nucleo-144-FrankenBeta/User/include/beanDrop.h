
#pragma once

#include "constants.h"
#include "switch.h"
#include "delayTimer.h"
#include "opto.h"
#include "beanGate.h"
#include "tempSensor.h"
#include "StepperGate.h"


class BeanDrop : public BeanGate{
  public:

    enum TYPE {
      V1_PA_LINEAR_ACTUATOR     = Constants::BD_V1_PA_LINEAR_ACTUATOR,
      V2_PNEUMATIC              = Constants::BD_V2_PNEUMATIC,
      V3_PA_LINEAR_ACTUATOR     = Constants::BD_V3_PA_LINEAR_ACTUATOR,
      V4_PNEUMATIC_SENSORS      = Constants::BD_V4_PNEUMATIC_SENSORS,
      V5_PNEUMATIC_SENSORS_R    = Constants::BD_V5_PNEUMATIC_SENSORS_R,
      V6_TEMPERATURE_SENSOR_R   = Constants::BD_V6_TEMPERATURE_SENSOR_R,
      V7_PYRA_EVT               = Constants::BD_V7_PYRA_EVT,
      V8_SR1_MAIN_BOARD_STEPPER = Constants::BD_V8_SR1_MAIN_BOARD_STEPPER,
      UNKNOWN,
    };

    BeanDrop(TYPE const,  Switch * const  openSwitch, 
                    Switch * const        closeSwitch, 
                    DigitalOutput * const openValve, 
                    DigitalOutput * const enable, 
                    DigitalOutput * const puffValve,
                    Opto * const          isOpen,
                    Opto * const          isClosed,
                    TempSensor    * const coolerTemp
                    );
    BeanDrop(TYPE const, Switch * const openSwitch, Switch * const closeSwitch, DigitalOutput * const puffValve );                // V1_PA_LINEAR
    BeanDrop(TYPE const, DigitalOutput * const open, DigitalOutput * const puffValve);                                            // V2_PNEUMATIC
    BeanDrop(TYPE const, Switch * const openSwitch, DigitalOutput * const enable, DigitalOutput * const puffValve);               // V3_PA_LINEAR
    BeanDrop(TYPE const, DigitalOutput * const open, DigitalOutput * const puffValve, Opto * const isOpen, Opto * const isClosed);// V4_PNEUMATIC
    BeanDrop(TYPE const, DigitalOutput * const open, Opto * const isOpen, Opto * const isClosed);                                 // V5_PNEUMATIC_R
    BeanDrop(TYPE const, DigitalOutput * const open, Opto * const isClosed, TempSensor * const coolerTemp);                  // V6_TEMPERATURE_R
    BeanDrop(TYPE);                                                  // UNKNOWN
    ~BeanDrop() {};

    BeanDrop( BeanSlideStepperGate * beanSlideStepperGate) : _beanSlideStepperGate(beanSlideStepperGate) {
      _type = V8_SR1_MAIN_BOARD_STEPPER;
    };
 
  
    bool execOK(const BeanGate::COMMAND);
    BeanGate::Status status() ;
    char statusChar(){ return BeanGate::gateStatusChar(this->status()); };
    void pollTask();
    void coolTick(int coolTick){ _coolTick = coolTick; };
    void roastDuration( int roastDuration){ _actualRoastDuration = roastDuration; };

    SelfTestStatus runBIST( Status stCmd, char *msgBuffer, int bufferLen );

    bool runMotor(){
      //must call every iteration of main loop for responsive speed and acceleration control
      if (_beanSlideStepperGate){
        return _beanSlideStepperGate->runMotor();
      } 
      else return false;
    };
    bool doneMoving(){
      if (_beanSlideStepperGate){
        return _beanSlideStepperGate->doneMoving();
      } 
      else return true;
    };
  private:
    bool          _opening(){ return _openState;};
    bool          _closing(){ return not _openState;};

    BeanSlideStepperGate * _beanSlideStepperGate  {nullptr};

    void          _init(), _open(), _close();
    void          pollStepV1();
    void          pollStepPneumatic();
    void          pollStepV3();
    TYPE          _type;
    bool          _openState;
    Switch        *_openSwitch;
    Switch        *_closeSwitch;
    DigitalOutput *_openValve, *_enable;
    DigitalOutput *_puffValve;
    Opto          *_isOpen;
    Opto          *_isClosed;
    TempSensor    *_coolerTemp;

    int           _coolTick {0};
    int           _actualRoastDuration {0};
    int           _tick;
    uint32_t      _pollPeriod_ms;
    int32_t      _tickStart;
    int32_t      _tickPuffStart;
    int32_t      _tickPuffStop;
    int32_t      _tickEnd;
    int32_t      _tickOpen;
    int32_t      _tickAction;
    DelayTimer   _pollTimer;

    const uint32_t      _beanDropActionMaxTime = (3 * 1000 * 1000);
    const int           _openTick  = Constants::BeanDropOpenTimeUpS(Config::id());
    const int           _closeTick = Constants::BeanDropOpenTimeUpS(Config::id());
    void runAST( );
};


