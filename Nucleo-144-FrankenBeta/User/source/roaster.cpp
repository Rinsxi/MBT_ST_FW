// ---------------------------------------------------------------------------
// roaster.cpp
//
// Created: 7/7/2016
// ---------------------------------------------------------------------------

#include <assert.h>
#include "units.h"
#include "roaster.h"
#include "kiosk.h"
#include "constants.h"
#include "systemMonitor.h"

Roaster::Roaster()
    : _weight(10),
      _roastDone(false),
      _roastCurveValid(false),
      _roastDuration(0),
      _preheatTarget(_defaultpreheatTarget)
{

  _rpTime = new int[MaxRecords];
  _rpTemp = new float[MaxRecords];
  
  for (int i=0; i<MaxRecords; i++) {
    _rpTime[i] = 0;
    _rpTemp[i] = 0;
  }
     
};

Roaster::~Roaster(){
    delete _rpTime;
    delete _rpTemp;
};


ProfileError
Roaster::getProfile(size_t const recNum, int &time, float &temp){
  ProfileError  rc;
  if( recNum < MaxRecords ){
    time = _rpTime[recNum];
    temp = _rpTemp[recNum];
    rc = ProfileError::Success;
  }else{
    rc = ProfileError::Error;
  }
  return rc;
}

ProfileError
Roaster::setProfile(size_t const recNum, int const time, float const temp){
  bool          oldValid = _roastCurveValid;
  ProfileError  rc;
  if( recNum < MaxRecords ){
    _rpTime[recNum] = time;
    _rpTemp[recNum] = temp;
    // time equal to zero means last point in curve
    // any thing else means we are not yet to the end
    _roastCurveValid = (0 == time);
    rc = ProfileError::Success;
  }else{
    _roastCurveValid = false;
    rc = ProfileError::Error;
  }
  if( oldValid != _roastCurveValid ){
    g_sysMon->printf("Roaster:: roast curve %scomplete\r",
        _roastCurveValid ? ""  : "is now NOT ");
    // update our _roastDuration
    _roastDuration = _roastCurveValid ? this->finalTime() : 0;
  }
  return rc;
}
// one shot from FSM transition: ST_PREHEAT
bool Roaster::preheatTarget(float &target)
{
  _roastDone = false;

  target = preheatTarget();
  return target > 0;
}
 
// Set the roastTemp
bool Roaster::roastTemp(int const tick, float &roastTemp)
{

  _tick = tick;
  if( _roastDone ){
    return false;
  }

  int dummyTime;
  _roastDone = !_readRoastCurve( tick, roastTemp, dummyTime );

  return !_roastDone;
}

bool
Roaster::roastTemp(float &roastTemp, int const offset ){
  int dummyTime;
  _readRoastCurve( _tick + offset, roastTemp, dummyTime);
  return true;
}

float
Roaster::finalTempC(int &roastDuration, bool const log){
  float tempC       = 0.0;
  float dummySlope;
  // Get the roastDuration so we can compute the final temp
  this->_readRoastCurve( 2 * MaxRoastTick, tempC, dummySlope, roastDuration );
  this->_readRoastCurve( roastDuration, tempC, dummySlope, roastDuration );
  
  if(log){
    g_sysMon->printf("Roaster:: final roast time %d:%02d, temp %dF\r", roastDuration / 60, roastDuration % 60, Units::degCtoF( tempC ));
  }

  return tempC;
}

bool
Roaster::_readRoastCurve( int const tick, float &tempC, float &slope, int &time ){
  bool tableEnd, active;
  
  time = 0;
  int i {0};
  while( (time <= tick) && 
      not (tableEnd = ((i >= MaxRecords) || (0 == this->_profileTime(i) ))) ){
    time += this->_profileTime(i++);
  };

  active = not tableEnd || (tick < (time - 1));

  // slope for interpolation & control prediction
  slope = (this->_profileTemp(i) - this->_profileTemp(i-1)) / float(this->_profileTime(i-1));
  // Straight line interpolation of the roast curve
  tempC = this->_profileTemp(i-1) + slope * (tick - (time - this->_profileTime(i-1)));

  return active;
}

bool
Roaster::_readRoastCurve( int const tick, float &tempC, int &time ){
  float dummySlope = 0.0;
  return this->_readRoastCurve( tick, tempC, dummySlope, time );
}

bool
Roaster::_readRoastCurve( int const tick, float &slope ){
  float tempC     = 0.0;
  int   duration  = 0;
  return this->_readRoastCurve( tick, tempC, slope, duration );
}

// Conveniece functions
int
Roaster::_profileTime(size_t const recNum) {
  // Initialize local variables. if getProfile has an error, return these defaults
  int   time = 0;
  float temp = 0.0;
  getProfile(recNum, time, temp );
  return time;
}
float
Roaster::_profileTemp(size_t const recNum) {
  // Initialize local variables. if getProfile has an error, return these defaults
  int   time = 0;
  float temp = 0.0;
  getProfile(recNum, time, temp );
  return temp;
}
