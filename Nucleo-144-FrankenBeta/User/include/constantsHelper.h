//
// constantsHelper.h
//
//  A place to do conversions from constants for better looking equations
//
#pragma once

  static constexpr int beanExitStepsPlus(Config::MODEL const id)          {return (beanExitSteps(id) * (100 + beanExitStepMarginPercent(id))) / 100;};

  static constexpr int RO_VFDfromPWM(Config::MODEL id, int pwm, int maxFreq ){
    return Constants::pwmInterpolate( RO_VFD_MIN_PWM(id), RO_VFD_MIN_FREQ(id), RO_VFD_MAX_PWM(id), maxFreq, pwm );
  };
  //{
  //  return  (pwm < Constants::_RO_VFD_MID_PWM_VALUE) 
  //    ? (pwm * (Constants::_RO_VFD_FREQ_AT_PWM_MID - Constants::_RO_VFD_FREQ_AT_PWM_0)) / 
  //        Constants::_RO_VFD_MID_PWM_VALUE + Constants::_RO_VFD_FREQ_AT_PWM_0
  //    : ((pwm - Constants::_RO_VFD_MID_PWM_VALUE) * (Constants::_RO_VFD_FREQ_AT_PWM_1000 - Constants::_RO_VFD_FREQ_AT_PWM_MID)) / 
  //      (1000 - Constants::_RO_VFD_MID_PWM_VALUE) + Constants::_RO_VFD_FREQ_AT_PWM_MID;
  //};

  static constexpr int MAN_VFDfromPWM(Config::MODEL const id, int pwm, int maxFreq ) {
    return Constants::pwmInterpolate( MAN_VFD_MIN_PWM(id), MAN_VFD_MIN_FREQ(id), MAN_VFD_MAX_PWM(id), maxFreq, pwm );
  };
//  {
//    return  (pwm < Constants::_MAN_VFD_MID_PWM_VALUE) 
//      ? (pwm * (Constants::_MAN_VFD_FREQ_AT_PWM_MID - Constants::_MAN_VFD_FREQ_AT_PWM_0)) / 
//          Constants::_MAN_VFD_MID_PWM_VALUE + Constants::_MAN_VFD_FREQ_AT_PWM_0
//      : ((pwm - Constants::_MAN_VFD_MID_PWM_VALUE) * (Constants::_MAN_VFD_FREQ_AT_PWM_1000 - Constants::_MAN_VFD_FREQ_AT_PWM_MID)) / 
//        (1000 - Constants::_MAN_VFD_MID_PWM_VALUE) + Constants::_MAN_VFD_FREQ_AT_PWM_MID;
// };

  static constexpr float RO_HTRMAXfromPWM(Config::MODEL const id, int pwm){
    return Constants::pwmInterpolate( 0, int(Units::degFtoC(Constants::tempRoastMaxAirDefaultF(id) - Constants::RO_HEATERMAX_ADJUSTF(id)) + .5), 
        RO_VFD_MIN_PWM(id), int(Units::degFtoC(Constants::tempRoastMaxAirDefaultF(id)) + .5), pwm );
  };

//  {
//    return  ((pwm < Constants::_RO_VFD_MID_PWM_VALUE)
//      ? (pwm * Units::deltaFtoC(Constants::RO_HEATERMAX_ADJUSTF(id))) / Constants::_RO_VFD_MID_PWM_VALUE - Units::deltaFtoC(Constants::RO_HEATERMAX_ADJUSTF(id))
//      : 0 ) + Units::degFtoC(Constants::tempRoastMaxAirDefaultF(id));
//  };


//  This has moved to Options
//  static constexpr int PH_VFDfromPWM(Config::MODEL const id, int pwm){

//  This has moved to Options
//  static constexpr int RR_VFDfromPWM(Config::MODEL const id, int pwm) {

static constexpr int computedVfdMaxRoast( Config::MODEL const id, 
                                          int const altitudeFeet ) {
  return ( altitudeFeet > Constants::maxAltitudeForvfd(id) ) ? Constants::VFD_maxFreq(id) :
    ((Constants:: VFD_maxFreq(id) - Constants::vfdMaxRoast(id)) * altitudeFeet) / Constants::maxAltitudeForvfd(id) +
    Constants::vfdMaxRoast(id); }; 

static constexpr int RO_BlowerPWMfromRoastPWM(Config::MODEL const id,int roastPWM){
  return Constants::pwmInterpolate(0, Constants::RO_VFD_MIN_PWM(id), 1000, Constants::RO_VFD_MAX_PWM(id), roastPWM);
}
