#include <options.h>

Options::Options( NvStore *nvStore ) :
  _nvStore(nvStore),
  _options(NullSetting)
{
  _nvStore->read(NvStore::Int_roasterOptions, _options );
  if( 0 == (_options & InitializedInNvStore()) ){
    _options = DefaultOptions();
    _nvStore->write(NvStore::Int_preheatRampWaitS, static_cast<int32_t>(Constants::defaultPreheatRampWaitSeconds(_id)), true);
  }

  // make sure the read only options are set
  // no need to write to flash as the setter will always set these
  _options |= ReadOnlyOptions;

};

Config::MODEL Options::_id {Config::id()};

int
Options::preheatTimePlus( float const deltaT_C ){
  if( rampPreheatEnable() || Constants::alwaysUseRampPreheatFormula(_id) ){
    return int( deltaT_C / Constants::rampPreheatRateOfRiseCperSecond(_id) + Constants::preheatRampCatchUpDelayS(_id) );
  }else{
    return int( deltaT_C / Constants::noRampPreheatRateOfRiseCperSecond(_id) );
  };
};

int
Options::preheatTimeEstimateS( float const target, float const tempC, int const heatingS)
  {
    float coldTarget = target - float(Units::deltaFtoC(this->startTempOffsetF() + 10));
    int result = 0;

    // Add the initial wait before we start the ramp, in case of cool, this happens after the cooling
    // This is presently only used when preheat is ramped
    int turnOnDelay = 120;
    if( turnOnDelay > heatingS ){
      result += turnOnDelay - heatingS;
    }
    if( heatingS == 0 ){  // if cooling
      result += int( Units::max( tempC - coldTarget , 0.0) / Constants::coolingRateDuringPreheat(this->_id) ); // Time to cool
      result += preheatTimePlus( target - coldTarget ); // Ramp time from cold target
    }else{
      result += preheatTimePlus( target - tempC );      // Ramp time from current temp when heating
    }
    return 0 < result ? result : 0;
  };

int
Options::startTempOffsetF( Config::MODEL id ){
  return this->rampPreheatEnable() ?
    Constants::rampStartTempOffsetF(id) :
    Constants::noRampStartTempOffsetF(id) ;
};

int
Options::PH_VFD_MAX_FREQ( Config::MODEL const id ){
  return this->rampPreheatEnable() ?
    Constants::rampvfdMaxPreheat(id) :
    Constants::noRampvfdMaxPreheat(id);
}

int
Options::PH_VFD_MIN_FREQ( Config::MODEL const id ){
  return this->rampPreheatEnable() ?
    Constants::ramp_PH_VFD_MIN_FREQ(id) :
    Constants::noRamp_PH_VFD_MIN_FREQ(id);
}

int
Options::PH_VFDfromPWM(int const pwm){
  return Constants::pwmInterpolate( Constants::PH_VFD_MIN_PWM(_id), PH_VFD_MIN_FREQ(), Constants::PH_VFD_MAX_PWM(_id), PH_VFD_MAX_FREQ(), pwm );
};

int
Options::PH_BYPfromPWM(int const pwm){
  return Constants::pwmInterpolate( 0, Constants::bypassMaxOpen(_id), Constants::PH_VFD_MIN_PWM(_id), 0, pwm );
};

int
Options::RR_VFDfromPWM(int const pwm) {
  return Constants::pwmInterpolate( Constants::RR_VFD_MIN_PWM(_id), Constants::RR_VFD_MIN_FREQ(_id), Constants::RR_VFD_MAX_PWM(_id), RR_VFD_MAX_FREQ(), pwm );
};

int
Options::RR_BYPfromPWM(int const pwm) {
  return Constants::pwmInterpolate( 0, Constants::bypassMaxOpen(_id), Constants::RR_VFD_MIN_PWM(_id), 0, pwm );
};
