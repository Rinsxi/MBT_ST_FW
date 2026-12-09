// ---------------------------------------------------------------------------
// pid.h
//
// Description: PID control loop code
//
// Created: 2018-07-18
// Copyright 2018 Bellwether Coffee
// ---------------------------------------------------------------------------

#pragma once

#include "cmd.h"
#include "tempSensor.h"
#include "units.h"
#include "constants.h"
#include "deltaAverage.h"
#include "roaster.h"

#if SERVOHISTORY
class ServoObserver {
public:
  ServoObserver() {};
  ~ServoObserver() {};
  virtual void newData_ISR(uint32_t time_us, int refPos, int pos,
                           int pwm, float velErr) = 0; // pure virtual
};
#endif

enum TargetMode{
  Normal,
  Frozen,
};

class PID {

public:
  // Note the name order must match what the App already knows,
  // noting that mixer is now properly called diverter here
  enum Name {
    ROAST_LIMITER = 1,  //keep numbers after diverter removal
                        // (diverter was 0)
    AIR_CONTROLLER,
    BLOWER_LIMITER,
    INLET_CONTROLLER = BLOWER_LIMITER,
    NUM_PIDS,
  };

  enum Status {
    PID_IDLE = 0,
    PID_DISABLED,
    PID_ACTIVE,
    PID_ERROR, // tbd
  };

  enum Type {
    PROPORTIONAL = 0, // servo on BO TC only
    ON_OFF,           // modified bang-bang servo
  };

  enum Auto {
    MANUAL,
    SEMI,
    AUTO,
  };

  enum Error {
    SUCCESS       = 0,
    IDLE,
    TEMP_SENSOR,
    NO_UPDATE,
  };

  PID(Name name, Type type, TempSensor *, int kpDefault, int kiDefault, int kdDefault);
  PID(Name name, Type type, TempSensor *, int kpDefault, int kiDefault, int kdDefault, Roaster *);
  PID(Name name, Type type, TempSensor *, int kpDefault, int kiDefault, int kdDefault,            DeltaAverage *);
  PID(Name name, Type type, TempSensor *, int kpDefault, int kiDefault, int kdDefault, Roaster *, DeltaAverage *);
  ~PID() {};

#if SERVOHISTORY
  // for observers
  void registerObserver(ServoObserver *obs);
  void unregisterObserver();
#endif

  // getters
  // pwmPct is the same as _output iff _maxDutyCycle = 1000.0
  virtual int getPwmPct() {return int(_output + 0.5);};
  float getOutput() {return _output; };

  void getParams(int &kp, int &ki, int &kd){
    kp = _kp; ki = _ki; kd = _kd;
  };
  float getTarget() const { return _targetC; };
  int getIntPErrPWM() {return _cs.intPErrPWM;};
  Auto getAuto() const { return _auto; };
  const char * getAutoStr();
  float getDerr() {return _cs.dErr; };
  float tempC() {return _tempC;};
  float dTdt() {return _tempC - _tempCprevious;};

  // setters
  Error setParams(const int kp, const int ki, const int kd, bool clear = false){
    _kp = kp; _ki = ki; _kd = kd;
    if(clear){
      clearControlState();
    }
    logParams();
    return SUCCESS;
  };
  void clear(){ clearControlState();};

  void clearIntegrator(){
    _cs.intPErr    = 0;
    _cs.intPErrPWM = 0;
  };

  void setTarget(const float target);
  void targetControl(const TargetMode, const float target);
  void setAuto(const Auto val) { _auto = val; };
  void setTempSensor(TempSensor *val) {
    _tempSensor = val;
    _tempSensor->getFValue(_tempC);
    _secondSensor = NULL;
  };
  void setTempSensor(TempSensor *t1, TempSensor *t2) {_tempSensor = t1; _secondSensor = t2;};
  void setCoefficients(int c1, int c2) {_coefficient[0] = c1; _coefficient[1] = c2;};
  void setPIDCoefficients(int kp, int ki, int kd);

  virtual int getMaxDutyCycle() { return int(this->_maxDutyCycle + 0.5);};

  // Limiters only, to pacify Controllers
  virtual void setMaxTemp(float){};
  virtual float getMaxTemp() {return 0.0;};
  virtual void  setMinTemp(const float) {};

  virtual void setFinalRoastTemp(float val){_finalRoastTemp = val;};
  virtual void disableLimiterSetTarget() {};    // no op unless needed
                                                //
  virtual float getMaxDefaultTemp() { return 0.0;};

  // Controllers only, to pacify Limiters
  void setMaxDutyCycle(const float val) { _maxDutyCycle = val; };
  void setMinDutyCycle(const float val) { _minDutyCycle = val; };
  virtual void setMaxDutyCycle(const int val) { _maxDutyCycle = float(val); };
  virtual void setMinDutyCycle(const int val) { _minDutyCycle = float(val); };
  virtual void setPwmPct(const int) {};         // no op unless needed
  virtual void setAltSensor( TempSensor * const altSensor ){_altSensor = altSensor;};
  float getControlTemp()
  {
    float tempC, tempSecondaryC;
    _tempSensor->getFValue( tempC );

    if( _altSensor ){
      _altSensor->getFValue( tempSecondaryC );
      tempC = Units::max( tempC, tempSecondaryC );
    }
    return tempC;
  }

  // Both and _any_ new derivatives must implement this (too bad we're not pure)
  virtual void ISR() {};

  //
  void loadDefaultParams(){
    _kp = _kpDefault; _ki = _kiDefault; _kd = _kdDefault;
    logParams();
  };
  void setMaxTarget(const float val) {_maxTarget = val;};
  void setEnable(bool);

  void  pErrMult(const int val)       { _pErrMult     = val; };
  int   pErrmult()                    { return _pErrMult;};
  void  kFeedForward(const int val)   { _kFeedForward = val; };
  int   kFeedForward()                {return _kFeedForward; };
  void  kFFLookAhead(const int secs)  { _kFFLookAhead = secs; };
  int   kFFLookAhead()                {return _kFFLookAhead; };

  void outOffset(const int val)     { _cs.outOffset    = val; };
  int totalCount(){ return _totalCounter;};
  int updateCount(){ return _updateCounter;};

  struct ControlState {
    int   lastPErr;     // Proportional Error
    int   intPErr;      // Integral error term
    int   intPErrPWM;   // Integral error contribution to PWMs
    float dErr;         // differential error
    int   ffOut;        // Feed Forward term
    int   outOffset;

  };
  struct ControlContributions {
    int p;
    int i;
    int d;
    int f;
  };

  
  ControlContributions& cc() { return _cc; };
  void negativeIerr(bool const val){ _negativeIerr = val;};
  void logParams();
  void setIntPErr( const int val ){ _cs.intPErr = val; };

protected:

  // called by servo loop timer
  Error doPid();
  Error doPid(const float tempC);
  float _maxDutyCycle, _minDutyCycle;
  void _setOutput(float val){if(PID_DISABLED != _status) {_output = val;};};
  TempSensor *_tempSensor;
  float         _maxTemp;
  float         _finalRoastTemp {0.0};
  TempSensor    *_altSensor     {nullptr};

private:

  // Have to specify the PID to log here since Constants doesn't know about objects....
  static constexpr PID::Name pidLogName()                   {return PID::INLET_CONTROLLER;};

  // handles to other modules
  TempSensor *_secondSensor;
  int _coefficient[2];
#if SERVOHISTORY
  ServoObserver* _obs;
#endif

  float _targetC, _tempC, _tempCprevious;
  volatile float _maxTarget;
  volatile float _output;

  static const int _ioScaleFactor = 10;
  static const int _kFactor       = 1000;   // Scale factor so KioskControl has more
                                            // resolution for setting the PID parameters
  static const int _maxIntErr     = 64000 * _ioScaleFactor;  // Bound of the _cs.intPErr, bot + and -
  // settings
  int _kp; // * (P)roportional Tuning Parameter
  int _kpDefault;
  int _ki; // * (I)ntegral Tuning Parameter
  int _kiDefault;
  int _kd; // * (D)erivative Tuning Parameter
  int _kdDefault;
  Name _name;
  Type _type;
  volatile Status _status;
  Auto _auto;
  int _isrRate;
  int _isrCounter;
  int _totalCounter;
  int _updateCounter;
  bool _targetMode;
  bool _negativeIerr;

  ControlState          _cs;
  ControlContributions  _cc;

  float _dErrInst;

  void clearControlState(){
    _cs.outOffset  = 0;
    _cs.dErr       = 0.0;
    _cs.intPErr    = 0;
    _cs.intPErrPWM = 0;
    _cs.lastPErr   = 0;
  };


  DeltaAverage *_deltaAverage;

  // For feed forward
  Roaster   *_roaster;
  int       _kFeedForward;
  int       _kFFLookAhead;


  int       _pErrMult;


  static char const * nameStr[NUM_PIDS];

};
