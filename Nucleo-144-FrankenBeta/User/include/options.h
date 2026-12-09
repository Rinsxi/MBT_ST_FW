// ---------------------------------------------------------------------------
// options.h
//
// Description: Roaster Options 
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 18-December2020
// ---------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdarg>
#include <cstdint>
#include "constants.h"
#include "nvStore.h"
#include "units.h"
#include "systemMonitor.h"

class Options{

public:

  Options( NvStore * );
  ~Options(){};

  enum RoasterOptions{
    NullSetting                     = 0,
    SaveRoasterOptions2NVStore      = 0x1<<0, //  0x0001
    BatchRoasting                   = 0x1<<1, //  0x0002
    DisablePreheatRamp              = 0x1<<2, //  0x0004
    EnableBeanConfirmation          = 0x1<<3, //  0x0008
    EnableBucketDetect              = 0x1<<4, //  0x0010
    EnableAST                       = 0x1<<5, //  0x0020
    DisablePostClearEvent           = 0x1<<6, //  0x0040
    EnablePostTcClearEvent          = 0x1<<7, //  0x0080
    EnableInterlockFailDescription  = 0x1<<8, //  0x0100
    EnableChaffElevatorNormallyClosed
                                    = 0x1<<9, //  0x0200
    EnableDualExitSensors           = 0x1<<10, // 0x0400
    EnablePWMdriverForExhaustBlower = 0x1<<11, // 0x0800
    UseSecondExhaustBlowerDriver    = 0x1<<12, // 0x1000

    // remember to update number of bits in cmd.cpp at [SET_ROAST_OPTIONS]

    Mask                            = 0x2fffffff, // Keep InitializedInNvStore
                                                  // from displaying
  };

  static int const  ReadOnlyOptions 
  {
    EnableBucketDetect 
    | EnableAST
    | EnableInterlockFailDescription
  };

  // setters
  void roaster(int const options){
    _options = options | ReadOnlyOptions;
    if( _options & SaveRoasterOptions2NVStore ){
      _options &= ~SaveRoasterOptions2NVStore;
      _nvStore->write(
        NvStore::Int_roasterOptions, int32_t(_options | InitializedInNvStore()), true  );
      _nvStore->read( NvStore::Int_roasterOptions, _options );
    }
  };

  // getters
  int roaster(){return _options & Mask; };
  bool includes(RoasterOptions const option) { return _options & option; }

  bool requireBeanConfirmation()
  {
    return true;
    // return bool(_options & EnableBeanConfirmation);
  }

  // ramp impacted preheat functions
  bool rampPreheatEnable( Config::MODEL const id = _id ){ 
    return (0 == (_options & DisablePreheatRamp)) && Constants::allowRampPreheat(id); };
  bool useAuxDuringPreheat( Config::MODEL const id = _id ){ 
    return not rampPreheatEnable() && Constants::useAuxForNoRampPreheat(id);};
  bool astEnable(){
      return (_options & EnableAST); };
  bool postClearEvtEnable(){
    return ( not (_options & DisablePostClearEvent) ); };
  bool postClearTcEvtEnable(){
    return _options & EnablePostTcClearEvent; };
  int preheatTimeEstimateS( float const target, float const tempC, int const heatingS );
  int startTempOffsetF( Config::MODEL const id = _id);
  int RR_VFD_MAX_FREQ( Config::MODEL const id = _id) { return this->PH_VFD_MAX_FREQ(); };
  int PH_VFDfromPWM(int const pwm);
  int PH_BYPfromPWM(int const pwm);
  int RR_VFDfromPWM(int const pwm);
  int RR_BYPfromPWM(int const pwm);
  int PH_VFD_MAX_FREQ( Config::MODEL const id = _id );
  int PH_VFD_MIN_FREQ( Config::MODEL const id = _id );

  int preheatRampWaitSeconds() {
    int32_t tmpInt = Constants::defaultPreheatRampWaitSeconds(_id);
    _nvStore->read( NvStore::Int_preheatRampWaitS, tmpInt );
    return tmpInt;
  };
  void preheatRampWaitSeconds(int const seconds){
    int32_t s = seconds;
    // Control the limits in the Cmd class, it informs the host...
    // s = Units::min( seconds, Constants::defaultPreheatRampWaitSeconds(_id) );
    // s = Units::max( s, 15 );
    _nvStore->write( NvStore::Int_preheatRampWaitS, s, true );
  }

  void print( int const options ){
    int mask;
    mask  = BatchRoasting;
      g_sysMon->printf("%4s 0x%04x(%4d) Batch Roasting\r"                   , mask & options ? "On" : "", mask, mask );
    mask  = DisablePreheatRamp;
      g_sysMon->printf("%4s 0x%04x(%4d) Disable Preheat Ramp\r"             , mask & options ? "On" : "", mask, mask );
    // mask  = EnableBeanConfirmation;
    //   g_sysMon->printf("%4s 0x%04x(%4d) Enable Bean Confirmation Required\r", mask & options ? "On" : "", mask, mask );
    mask  = EnableBucketDetect;
      g_sysMon->printf("%4s 0x%04x(%4d) Enable Bucket Detect\r"             , mask & options ? "On" : "", mask, mask );
    mask  = EnableAST;
      g_sysMon->printf("%4s 0x%04x(%4d) Enable AST\r"                       , mask & options ? "On" : "", mask, mask );
    mask  = DisablePostClearEvent;
      g_sysMon->printf("%4s 0x%04x(%4d) Disable POST Clear Event\r",          mask & options ? "On" : "", mask, mask );
    mask  = EnablePostTcClearEvent;
      g_sysMon->printf("%4s 0x%04x(%4d) Enable POST TC Clear Event\r"       , mask & options ? "On" : "", mask, mask );
    mask  = EnableInterlockFailDescription;
      g_sysMon->printf("%4s 0x%04x(%4d) Enable Interlock Fail Description\r", mask & options ? "On" : "", mask, mask );
    mask  = EnableChaffElevatorNormallyClosed;
      g_sysMon->printf("%4s 0x%04x(%4d) Enable Chaff Elevator Normally Closed\r", mask & options ? "On" : "", mask, mask );
    mask  = EnableDualExitSensors;
      g_sysMon->printf("%4s 0x%04x(%4d) Enable Dual Bean Exit Sensors\r",        mask & options ? "On" : "", mask, mask );
    mask  = EnablePWMdriverForExhaustBlower;
      g_sysMon->printf("%4s 0x%04x(%4d) Enable PWM Driver for Exhaust Blower\r", mask & options ? "On" : "", mask, mask );
    mask  = UseSecondExhaustBlowerDriver;
      g_sysMon->printf("%4s 0x%04x(%4d) Enable Secondary Bldc Driver for Exhaust Blower\r", mask & options ? "On" : "", mask, mask );
  }

protected:

private:
  static int constexpr  InitializedInNvStore()  {return 0x1<<31;};
  static int constexpr  DefaultOptions() {
    int mask = 0;
    if (Constants::useDeltaFanForExhaust( Config::id() )){
      mask |= EnablePWMdriverForExhaustBlower;
    }
    else if ( Constants::doubleBldcExhaustEnableDefault( Config::id() )){
      mask |= UseSecondExhaustBlowerDriver; 
    }
    return mask | ReadOnlyOptions;
  };

  NvStore               *_nvStore;
  static Config::MODEL  _id;
  int32_t               _options;

  int preheatTimePlus( float const deltaT_C );

};

extern Options *g_options;
