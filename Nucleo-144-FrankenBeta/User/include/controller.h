#include "tempSensor.h"
#include "swPwm.h"
#include "hwPwm.h"
#include "pid.h"

#pragma once

class Controller: public PID {

  public:
    Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, 
    HwPwm *hwPwm, SwPwm *swPwm,
    int kpDefault, int kiDefault, int kdDefault, DeltaAverage *, float maxTemp );

    Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, SwPwm *swPwm,
      int kpDefault, int kiDefault, int kdDefault, DeltaAverage * ); 
    Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, HwPwm *hwPwm,
      int kpDefault, int kiDefault, int kdDefault, DeltaAverage * ); 
    Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, SwPwm *swPwm,
      int kpDefault, int kiDefault, int kdDefault, DeltaAverage *, float maxTemp ); 
    Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, HwPwm *hwPwm,
      int kpDefault, int kiDefault, int kdDefault, DeltaAverage *, float maxTemp ); 


    //setters
    void setMaxDutyCycle(const int val);
    void setPwmPct(const int);

    void ISR();



  private:
    void _updateOutput();

    PID::Name   _name;
    SwPwm       *_swPwm;
    HwPwm       *_hwPwm;
    TempSensor  *_tempSensor;
};

    

  
