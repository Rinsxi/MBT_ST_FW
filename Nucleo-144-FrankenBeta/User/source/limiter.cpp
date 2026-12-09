#include "limiter.h"
#include "units.h"

Limiter::Limiter( PID::Name name, PID::Type type, TempSensor *tempSensor, 
    PID *pid, PID *pid2, PID *pid3,
    int kpDefault, int kiDefault, int kdDefault, Roaster *roaster, DeltaAverage *deltaAverage, float minDefaultTemp, float maxDefaultTemp )
  :
  PID::PID( name, type, tempSensor, kpDefault, kiDefault, kdDefault, roaster, deltaAverage ),
  _name(name),
  _pid(pid),
  _pid2(pid2),
  _pid3(pid3),
  _maxDefaultTemp(maxDefaultTemp),
  _maxTemp(maxDefaultTemp),
  _minTemp(minDefaultTemp)
{
  this->setTarget(0.0);
  this->_maxDutyCycle = _maxTemp;
  this->_minDutyCycle = _minTemp;
};

Limiter::Limiter( PID::Name name, PID::Type type, TempSensor *tempSensor, PID *pid,
  int kpDefault, int kiDefault, int kdDefault, DeltaAverage *deltaAverage, float minDefaultTemp, float maxDefaultTemp )
  : Limiter( name, type, tempSensor, pid, nullptr, nullptr, kpDefault, kiDefault, kdDefault, nullptr, deltaAverage, minDefaultTemp, maxDefaultTemp ) {}


float
Limiter::getMaxTemp(){
  return _maxTemp;
}

void 
Limiter::setMaxTemp(float val)
{
  this->_maxDutyCycle = _maxTemp = val;
  if(_name == PID::BLOWER_LIMITER)
  {
    if(_pid)
    {
      _pid->setMaxTarget(_maxTemp);
    }
    if(_pid2)
    {
      _pid2->setMaxTarget(_maxTemp);
    }
    if(_pid3)
    {
      _pid3->setMaxTarget(_maxTemp);
    }
  }
};

void 
Limiter::setMinTemp(float val)
{
  this->_minDutyCycle = _minTemp = val;
}

int
Limiter::getPwmPct(){
  // This gets us to 0->1000 pwmPct
  if(_maxTemp){
    return int((this->getOutput() - _minTemp) * 1000.0 / (_maxTemp - _minTemp));
  }else{
    return int(this->getOutput()); // Better bad data than unhandled exception
  }
}

void
Limiter::setPwmPct(const int val)
{
  // Convert the pwm to be in the range of 0 to _maxTemp
  this->_setOutput(float(val) * (_maxTemp - _minTemp) / 1000.0 + _minTemp);
  this->_updateOutputs();
}

void
Limiter::ISR(){
  PID::Error eCode;

  eCode = this->doPid( this->getControlTemp() );

  if( !(PID::SUCCESS == eCode || PID::IDLE == eCode ) ){
    return;
  }

  if(PID::AUTO == this->getAuto()){
    _updateOutputs();
  }
}

// Private functions

void
Limiter::_updateOutputs(){
  this->_updateOutput1(this->getOutput());
  this->_updateOutput2(this->getOutput());
}

void
Limiter::_updateOutput1(const float val){
  float tempC = val;
  float limiterC;
  float controllerC = 0.0f;

  if(PID::ROAST_LIMITER == _name){
    if( this->getPwmPct() >= Constants::roastLimiterBlowerMidPWM(Config::id()) ){
      limiterC = _maxBlowerOutputTemp();
    }else{
      limiterC = ((_maxBlowerOutputTemp() - Units::degFtoC(Constants::tempMinBlowerF(Config::id())) ) 
        * float(this->getPwmPct())) 
        / float(Constants::useRoastLimiterMidFix(Config::id()) 
            ? Constants::roastLimiterBlowerMidPWM(Config::id()) 
            : Constants::roastLimiterMidPWM(Config::id())) 
        + Units::degFtoC(Constants::tempMinBlowerF(Config::id()));
    }
  }else{
    if(tempC > _maxTemp){
      tempC = _maxTemp;
    }else if(tempC < _minTemp){
      tempC = _minTemp;
    }
    limiterC    = tempC;
    controllerC = tempC;
  }

  if(_pid){
    _pid->setTarget(limiterC);
  }
  if(_pid2){
    _pid2->setTarget(controllerC);
  }
}

void
Limiter::_updateOutput2(const float val){
  float tempC = val;

 if(tempC > _maxTemp){
    tempC = _maxTemp;
  }else if(tempC < _minTemp){
    tempC = _minTemp;
  }

  if(_pid3){
    _pid3->setTarget(tempC);
  }
}

float
Limiter::_maxAuxOutputTemp(){
  float outTemp = _finalRoastTemp + Units::deltaFtoC(Constants::tempMaxAuxDeltaF(Config::id()));
  if( outTemp > Units::degFtoC(Constants::tempMaxAuxMaxF(Config::id())) ){
    outTemp = Units::degFtoC(Constants::tempMaxAuxMaxF(Config::id()));
  }else if( outTemp < Units::degFtoC(Constants::tempMaxAuxMinF(Config::id())) ){
    outTemp = Units::degFtoC(Constants::tempMaxAuxMinF(Config::id()));
  }

  return outTemp;
}

float
Limiter::_maxBlowerOutputTemp(){
  float outTemp = _finalRoastTemp + Units::deltaFtoC(Constants::tempMaxBlowerDeltaF(Config::id()));
  if( outTemp > Units::degFtoC(Constants::tempMaxBlowerMaxF(Config::id())) ){
    outTemp = Units::degFtoC(Constants::tempMaxBlowerMaxF(Config::id()));
  }else if( outTemp < Units::degFtoC(Constants::tempMaxBlowerMinF(Config::id())) ){
    outTemp = Units::degFtoC(Constants::tempMaxBlowerMinF(Config::id()));
  }

  return outTemp;
}

