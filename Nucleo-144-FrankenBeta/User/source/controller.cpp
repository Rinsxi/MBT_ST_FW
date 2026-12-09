#include "controller.h"

Controller::Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, 
    HwPwm *hwPwm, SwPwm *swPwm,
    int kpDefault, int kiDefault, int kdDefault, DeltaAverage *deltaAverage, float maxTemp ) 
  :
  PID::PID( name, type, tempSensor, kpDefault, kiDefault, kdDefault, deltaAverage ),
  _name(name),
  _swPwm(swPwm),
  _hwPwm(hwPwm),
  _tempSensor(tempSensor)
{
  _maxTemp = maxTemp;
  this->setTarget(0);
}

Controller::Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, SwPwm *swPwm,
  int kpDefault, int kiDefault, int kdDefault, DeltaAverage *deltaAverage ) 
  : Controller::Controller( name, type, tempSensor, NULL, swPwm, kpDefault, kiDefault, kdDefault, deltaAverage, 0.0 ){}

Controller::Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, HwPwm *hwPwm,
  int kpDefault, int kiDefault, int kdDefault, DeltaAverage *deltaAverage ) 
  : Controller::Controller( name, type, tempSensor, hwPwm, NULL, kpDefault, kiDefault, kdDefault, deltaAverage, 0.0 ){}

Controller::Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, SwPwm *swPwm,
  int kpDefault, int kiDefault, int kdDefault, DeltaAverage *deltaAverage, float maxTemp ) 
  : Controller::Controller( name, type, tempSensor, NULL, swPwm, kpDefault, kiDefault, kdDefault, deltaAverage, maxTemp ){}

Controller::Controller( PID::Name name, PID::Type type, TempSensor *tempSensor, HwPwm *hwPwm,
  int kpDefault, int kiDefault, int kdDefault, DeltaAverage *deltaAverage, float maxTemp ) 
  : Controller::Controller( name, type, tempSensor, hwPwm, NULL, kpDefault, kiDefault, kdDefault, deltaAverage, maxTemp ){}

void Controller::ISR(){

  Error eCode;

  /* run doPid to determine PID output */
  eCode = this->doPid( this->getControlTemp() );

  if( !(PID::SUCCESS == eCode || PID::IDLE == eCode) ){
    return;
  }

  /* if were in auto mode controller will update hw/sw PWM based on PID output */
  if(PID::AUTO == this->getAuto()){
    this->_updateOutput();
  }
}

void Controller::setMaxDutyCycle(const int val)
{
  this->_maxDutyCycle = float(val);
  if(this->getOutput() > this->_maxDutyCycle){
    this->_setOutput(_maxDutyCycle);
    this->_updateOutput();
  }
}

void Controller::setPwmPct(const int val)
{
  this->_setOutput(float(val)); //pid.cpp must know this!
  this->_updateOutput();
}

// Private functions
void Controller::_updateOutput(){
  int pwm = int(this->getOutput() + 0.5);
  if(_swPwm){
    _swPwm->setDutyCycle(pwm);
  }else if(_hwPwm){
    _hwPwm->setDutyCycle(pwm);
  }
}
