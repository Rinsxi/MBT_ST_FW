// ---------------------------------------------------------------------------
// roaster.h
//    
// Description: Manages the roster operation.
//
// Created: 7/7/2016
// ---------------------------------------------------------------------------

#pragma once

#include "units.h"
#include "constants.h"

enum class ProfileError {
  Success,
  Error,
};

class Roaster {
public:
  static const int MaxRecords   = 100;
  static const int MaxRoastTick = 15 * 60; // seconds

  Roaster();
  ~Roaster();

  bool preheatTarget(float &);
  // Host STMP writes _preheatTarget, but drum preheat uses the firmware default.
  float preheatTarget() const { return _defaultpreheatTarget; }
  void setpreheatTarget(const float temp) { _preheatTarget = temp; }

  bool roastTemp(int const tick, float &roastTemp); 
  bool roastTemp(float &roastTemp, int const offset );
  bool roastDone() { return _roastDone; }
  bool roastSlope(int const lookAheadSeconds, float &slope) {return _readRoastCurve( _tick + lookAheadSeconds, slope );};

  int weight() const { return _weight; }
  void weight(const int weight) { _weight = weight; }

  ProfileError getProfile(size_t const recNum, int &time, float &temp);
  ProfileError setProfile(size_t const recNum, int const time, float const temp);
  void invalidateProfile() { _roastCurveValid = false; };

  float finalTempC(int &finalRoastTime, bool const log = true);
  float finalTempC() {int t; return finalTempC(t, false);};
  int   finalTime() {int t; finalTempC(t, false); return t;};

  int tick() const {return _tick; };

  bool roastCurveValid(){ return _roastCurveValid && _roastDuration > 60;};


private:
// private member functions
  // constants
  const float _defaultpreheatTarget = Units::degFtoC(Constants::defaultpreheatTargetF(Config::id()));

  // components
  float       _preheatTarget;
  int         _weight;

  int*        _rpTime;
  float*      _rpTemp;
  bool        _roastCurveValid;
  int         _roastDuration;

  int         _tick;

  bool        _roastDone;
 
  bool        _readRoastCurve( int const tick, float &tempC, float &slope, int &time );
  bool        _readRoastCurve( int const tick, float &tempC, int &time );
  bool        _readRoastCurve( int const tick, float &slope );

  // Conveniece functions
  int         _profileTime(size_t const recNum);
  float       _profileTemp(size_t const recNum);
};
