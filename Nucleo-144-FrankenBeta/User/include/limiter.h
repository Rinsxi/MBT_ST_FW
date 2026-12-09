
#pragma once

#include "tempSensor.h"
#include "swPwm.h"
#include "hwPwm.h"
#include "controller.h"
#include "pid.h"

class Limiter: public PID {

  public:
    Limiter( PID::Name name, PID::Type type, TempSensor *tempSensor, 
//      Limiter *limiter, Controller *controller, Controller *controller2,
        PID     *pid,     PID        *pid2,       PID        *pid3,
        int kpDefault, int kiDefault, int kdDefault, Roaster *, DeltaAverage *deltaAverage, float minDefaultTemp, float maxDefaultTemp ); 

    Limiter( PID::Name name, PID::Type type, TempSensor *tempSensor, PID *pid,
      int kpDefault, int kiDefault, int kdDefault, DeltaAverage *deltaAverage, float minDefaultTemp, float maxDefaultTemp ); 

    void ISR();

    // getters
    float   getMaxTemp();
    float   getMaxDefaultTemp() {return _maxDefaultTemp;};
    int     getMaxDutyCycle() override {return int(_maxDutyCycle + 0.5);};
    int     getPwmPct();
    float   fcd() { return this->getPwmPct() ? this->dTdt() / float(this->getPwmPct()) : 0.0;};

    // setters
    void    setPwmPct(const int);
    void    setMaxTemp(const float);
    void    setMinTemp(const float);


    void    disableLimiterSetTarget() { _pid = nullptr;};

  private:
    PID::Name   _name;
    PID         *_pid2;
    PID         *_pid3;
    PID         *_pid;

    float       _minTemp, _maxTemp;
    float       _maxDefaultTemp;
    float       _maxAuxOutputTemp();
    float       _maxBlowerOutputTemp();
    int         _limitedPwmPct;

    void _updateOutputs();
    void _updateOutput1(const float val);
    void _updateOutput2(const float val);

};

    

  
