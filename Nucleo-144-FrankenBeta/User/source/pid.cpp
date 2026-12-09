
// ---------------------------------------------------------------------------
// pid.cpp
//    
// Created: 2016-07-18
// ---------------------------------------------------------------------------

#include <stdio.h>   // for NULL
#include "units.h"
#include "delayTimer.h"
#include "errorHandler.h"
#include "kiosk.h" // +JME
#include "constants.h"
#include "pid.h"
#include "systemMonitor.h"
#include "deltaAverage.h"

extern ErrorHandler* g_errorHandler;

const char *
PID::nameStr[] {
    nullptr,              // Index 0 (unused - diverter was removed)
    "roastLimiter",       // ROAST_LIMITER = 1
    "airController",      // AIR_CONTROLLER = 2
    "blowerLimiter",      // BLOWER_LIMITER = 3
};
 

PID::PID(Name name, Type type, TempSensor *tempSensor, int kpDefault, int kiDefault, int kdDefault, Roaster *roaster, DeltaAverage *deltaAverage)
  :
  _name(name),
  _type(type),
  _tempSensor(tempSensor),
  _secondSensor(NULL),
#if 0
  _obs(NULL),
#endif
  _maxDutyCycle(1000.0),
  _minDutyCycle(0.0),
  _targetC(0.0),
  _output(0.0),

  _kpDefault(kpDefault),
  _kiDefault(kiDefault),
  _kdDefault(kdDefault),
  _kp(kpDefault), _ki(kiDefault), _kd(kdDefault),
  _status(PID_IDLE),
  _cs{.intPErr = 0, .intPErrPWM = 0, .dErr = 0, .outOffset = 0},
  _cc{.p = 0, .i = 0, .d = 0, .f = 0},
  _auto(AUTO),
  _isrRate(1000),
  _isrCounter(0),
  _totalCounter(0),
  _updateCounter(0),
  _maxTarget(0),
  _targetMode(TargetMode::Normal),
  _dErrInst(0),
  _deltaAverage(deltaAverage),
  _roaster(roaster),
  _pErrMult(0),
  _kFeedForward(0),
  _kFFLookAhead(0),
  _altSensor(nullptr),
  _coefficient {0,0}
{};


PID::PID(Name name, Type type, TempSensor *tempSensor, int kpDefault, int kiDefault, int kdDefault ) :
  PID::PID(name, type, tempSensor, kpDefault, kiDefault, kdDefault, nullptr, nullptr ){}

PID::PID(Name name, Type type, TempSensor *tempSensor, int kpDefault, int kiDefault, int kdDefault, Roaster *roaster ) :
  PID::PID(name, type, tempSensor, kpDefault, kiDefault, kdDefault, roaster, nullptr ){}

PID::PID(Name name, Type type, TempSensor *tempSensor, int kpDefault, int kiDefault, int kdDefault, DeltaAverage *deltaAverage ) :
  PID::PID(name, type, tempSensor, kpDefault, kiDefault, kdDefault, nullptr, deltaAverage ){}


#if SERVOHISTORY
void PID::registerObserver(ServoObserver *obs) {
    _obs = obs;
}

void PID::unregisterObserver() {
  _obs = NULL;
}
#endif

const char *
PID::getAutoStr(){
  switch(this->_auto){
    case MANUAL:
      return "M";
    case SEMI:
      return "S";
    case AUTO:
      return "A";
    default:
      return " ";
  }
}

PID::Error PID::doPid(){
  float tempC, beanFrontC;
  if (_tempSensor->getFValue(tempC) != TempSensor::SUCCESS) {
    return TEMP_SENSOR;
  }

  // Hack in the computation of the roast ready computed temperature
  if( _secondSensor ){
    if(_secondSensor->getFValue(beanFrontC) != TempSensor::SUCCESS){
      return TEMP_SENSOR;
    }
    tempC = Constants::fOfDrumAndFront( tempC, beanFrontC, _coefficient[0], _coefficient[1] );
  }

  return doPid(tempC);
}

  
PID::Error PID::doPid(float const tempC)
{
  int maxDutyCycleX10 = int(_maxDutyCycle * float(_ioScaleFactor));
  int minDutyCycleX10 = int(_minDutyCycle * float(_ioScaleFactor));

  _totalCounter++;
  if(++_isrCounter < _isrRate){
    return NO_UPDATE;
  }
  _isrCounter = 0;

  _tempCprevious  = _tempC;
  _tempC          = tempC;

  if (_status != PID_ACTIVE) {
    return IDLE;
  }
  _updateCounter++;

  // compute proporitional error
  int pErr = int((_targetC - tempC) * float(_ioScaleFactor));

  // Use 
  if( (PID::ROAST_LIMITER == _name) && (0 < _pErrMult) ){
    pErr *= pErr * _pErrMult;
  };

  // compute differenttial error
  _dErrInst = float(pErr - _cs.lastPErr);
  if(_deltaAverage){
    _cs.dErr = _deltaAverage->dxDt(float(pErr));
  }else{
    _cs.dErr = _dErrInst;
  }

  // compute integral error
  int iErr = _cs.intPErr + pErr;


  // Put bounds on the integral wind up
  iErr = Units::min( iErr, _maxIntErr );
  iErr = Units::max( iErr, _negativeIerr ? -_maxIntErr : 0 );


  // compute and set new PWM, but don't update integral unless we are below
  // max
  int out = 0;

  _cc.f = 0; // must clear in case it is not computed...
  if(_roaster){
    float temp1, temp2;
    _roaster->roastTemp( temp1, 0 );
    _roaster->roastTemp( temp2, _kFFLookAhead );
    float slope = (temp2 - temp1) / _kFFLookAhead;
    _cc.f = int(_kFeedForward * slope);
  }
  _cc.p = _kp * pErr;
  _cc.d = int(float(_kd) * _cs.dErr + 0.5);
  out += 
        _cc.p +   // proportional
        _cc.d +   // derivative
        _cc.f     // feed forward
      ;
  out /=  _kFactor;
  out +=  (_cs.outOffset * 150)/100;
  int possiblePwm = out + (_ki * iErr) / _kFactor;

  // Handle the overshoot and undershoot for calculating out
  if ((possiblePwm <= maxDutyCycleX10) && (possiblePwm >= 0)) {
    // Update _cs.intPErr iff we are not pegged to the limit
    _cs.intPErr  = iErr;
    _cs.intPErrPWM = (_ki * iErr) / _kFactor;;    // Integral error contribution to PWM
    out += _cs.intPErrPWM;
  }
  if (possiblePwm > maxDutyCycleX10) {
    _cs.intPErr = Units::min( _cs.intPErr, iErr );
    out = maxDutyCycleX10;
  } 
  if (possiblePwm < 0) {
    _cs.intPErr = Units::max( _cs.intPErr, iErr );
    out = 0;
  }



  if( _maxTarget ){
    if( 
         ((PID::AIR_CONTROLLER == _name) 
          && (_tempC > (((_maxTemp > 0) ? _maxTemp : _maxTarget) + Units::deltaFtoC(Constants::defaultAirCutOffDeltaF(Config::id())))
         ))
    )
    {
      out = 0;
      /* Keep the integrator through the cutoff so PWM recovers quickly after overtemp clears */
    }
  }

  _cc.i = _ki * _cs.intPErr;


  if (_type == ON_OFF) {
    // use bang-bang w/ hysteresis
    // Only change if abs pErr > 2
    if (pErr < -2){
      out = minDutyCycleX10;
    }
    else if (pErr > 2){
      out = maxDutyCycleX10;
    }
  }
  else {
    out = (out * (maxDutyCycleX10 - minDutyCycleX10)) / maxDutyCycleX10 + minDutyCycleX10;
  }

#if SERVOHISTORY
  // add entry to servo history
  if (_obs) {
    _obs->newData_ISR(DelayTimer::time()/1000, int(_targetC), int(_tempC), out, 0);
  }
#endif

  _cs.lastPErr = pErr;

  // Update _output in AUTO or SEMI Auto modes
  if(MANUAL != _auto){
    _output = float(out)/float(_ioScaleFactor);
  }

  if(Constants::logPid(Config::id()) && _name == PID::pidLogName() )
  {
    g_sysMon->printf( "t %f4.0, p %d,i %d,d %1.1f,f %d,_i %d,pwm %d,_output %4.0f, out %4.0d, maxDCx10: %4.0d, rawMaxDC: %4.0f\r", _targetC, pErr, iErr, _cs.dErr, _cc.f, _cs.intPErr, possiblePwm, _output,out, maxDutyCycleX10, _maxDutyCycle );
  }

  return SUCCESS;
}

void PID::setTarget(const float target)
{
  if(TargetMode::Frozen == _targetMode){
    return;
  }
  if(_maxTarget && (target > _maxTarget)){
    _targetC = _maxTarget;
  }else{
    _targetC = target;
  }
  if(PID_DISABLED != _status){
    _status = (0.0 == _targetC) ? PID_IDLE : PID_ACTIVE;
  }
  if (_status == PID_IDLE) {

#if SERVOHISTORY
    // place an initial entry in the servo history
    if (_obs) {
      _obs->newData_ISR(DelayTimer::time()/1000, 0, 0, 0, 0);
    }
#endif

    _cs.lastPErr = 0;
    _cs.intPErr  = 0;
    _targetC   = 0.0;
    _output   = 0.0;
  }

}


void
PID::setEnable(bool val){
  _targetMode = TargetMode::Normal;
  if(val){
    _status = PID_IDLE;
    this->setTarget(_targetC);
  }else{
    this->setTarget(0.0);
    _status = PID_DISABLED;
  }
}

void
PID::targetControl(const TargetMode targetMode, const float target){
  _targetMode = TargetMode::Normal;
  setTarget(target);

  _targetMode = targetMode;
}

void
PID::logParams(){
  g_sysMon->printf("PID::%-18s: Kp=%5d, Ki=%5d, Kd=%5d, Kff=%7d, KlookAhead=%3ds\r",
      nameStr[_name], _kp, _ki, _kd, _kFeedForward, _kFFLookAhead );
}


void PID::setPIDCoefficients(int kp, int ki, int kd)
{
  _kp = kp; _kpDefault = kp;
  _ki = ki; _kiDefault = ki;
  _kd = kd; _kdDefault = kd;
  logParams();
}


