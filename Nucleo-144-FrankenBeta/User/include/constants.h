// --------------------------------------------------------------------------
//  constants.h
//
//  Description: Global machine constants
//
// --------------------------------------------------------------------------

#pragma once

#include <cmath>
#include <stdint.h>

#include "units.h"
#include "config.h"
#include "version.h"

class Constants {
public:

//
// These are the global constant definitions
// Note they may be of any type, float, bool, etc.
//
// Only use constexpr so there is a consistent interface for all constants
//

// Don't use FW_DEBUG for general debug logging, use the constant!
#if !defined(FW_DEBUG)
  static constexpr bool debugEnabled()                    {return false;};
#else
  static constexpr bool debugEnabled()                    {return true;};
#endif

  static constexpr int ACinputPowerVolts(Config::MODEL const id)                { switch(id){
                                                                                    case Config::model( Config::PS, 6 ):
                                                                                    case Config::model( Config::PS, 7 ):
                                                                                                          return 230; // London
                                                                                    case Config::model( Config::PS, 2 ): // 200V heater in 208V system
                                                                                    case Config::model( Config::PS, 3 ): // 200V heater in 208V system
                                                                                    case Config::model( Config::PS, 4 ): // 200V heater in 208V system
                                                                                    case Config::model( Config::PS, 5 ): // 200V heater in 208V system
                                                                                                          return 208;
                                                                                    default:
                                                                                                          return 240;
                                                                                  };
                                                                                }

  static constexpr int minACvoltageIn(Config::MODEL const id)                   { switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        default:
                                                                                          return 90;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int maxACvoltageIn(Config::MODEL const id)                   { switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        default:
                                                                                          return 240;
                                                                                      };
                                                                                  };
                                                                                };

  static constexpr int maxAirHeaterDutyCycle(Config::MODEL const id, int const v)
                                                                                { switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id))
                                                                                      {
                                                                                        default:
                                                                                          return 1000;
                                                                                        break;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int mainBlowerMaxRoastBeanLoadPWM(Config::MODEL const id)           {return 500; };
  static constexpr int mainBlowerMaxRoastPWM(Config::MODEL const id)                   {return 1000; };
  static constexpr int mainBlowerMinRoastPWM(Config::MODEL const id)                   {return 100; };
  static constexpr int maxCriticalThermocoupleErrors(Config::MODEL const id)    {return 5;};
  
  //  Air controller
  static constexpr bool enableHeaters(Config::MODEL const id)                   {return true;};

  static constexpr int airControllerRoastMaxDutyCycle(Config::MODEL const id)   {return 1000;};
  static constexpr int airControllerPreheatMaxDutyCycle(Config::MODEL const id) {return 1000;};

  static constexpr int tempMaxAirDefaultF(Config::MODEL const id)               { return 800; };
  static constexpr int tempRoastMaxAirDefaultF(Config::MODEL const id)          { return tempMaxAirDefaultF(id);};

  static constexpr int tempPreheatMaxAirDefaultF(Config::MODEL const id)        { return tempMaxAirDefaultF(id);};

  static constexpr float maxFinalRoastErrorC(Config::MODEL const id)            { return Units::deltaFtoC(10);};

  static constexpr int tempMinAirF(Config::MODEL const id)                      { 
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ): 
                                                                                                              return 450;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                        default:              return 450;
                                                                                    };
                                                                                  };
                                                                                };
  static constexpr int defaultAirCutOffDeltaF(Config::MODEL const id)           {return 150;}; /* 800 max air + 150 = 950F PWM cutoff */

  static constexpr int auxMaxPreheatPWM(Config::MODEL const id)                 {
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 2 ):
                                                                                                              return 1000;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        default:
                                                                                                              return 1000;
                                                                                    };
                                                                                  };
                                                                                }

  // Note this applies only to NON-ramped preheat
  static constexpr bool useAuxForNoRampPreheat(Config::MODEL const id)          { switch(Config::seriesFromID(id)){
                                                                                  case Config::PQ:
                                                                                  case Config::Q:
                                                                                  case Config::PR:
                                                                                  case Config::NR:
                                                                                  case Config::R:
                                                                                  case Config::PS:
                                                                                  case Config::NS:
                                                                                  case Config::S:
                                                                                      return true;
                                                                                  default:
                                                                                      return false;
                                                                                  };
                                                                                };
  static constexpr bool useAuxDuringPreheat(Config::MODEL const id)             { 
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                              return false;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        default:
                                                                                                              return false;
                                                                                    };
                                                                                  };
                                                                                };
  static constexpr unsigned int auxHeaterOnSeconds(Config::MODEL const id)      {return 30;};

  static constexpr int RO_HEATERMAX_ADJUSTF(Config::MODEL const id)             {return 250 - 32;};
  static constexpr int AIR_PID_Kp(Config::MODEL const id)                       {return 4000;};
  static constexpr int AIR_PID_Ki(Config::MODEL const id)                       {return 50;};
  static constexpr int AIR_PID_Kd(Config::MODEL const id)                       
                                                                                { switch(id){
                                                                                    case Config::model( Config::P, 2 ):
                                                                                    case Config::model( Config::P, 3 ):
                                                                                    case Config::model( Config::P, 4 ):
                                                                                                              return 0;
                                                                                    case Config::model( Config::P, 1 ):
                                                                                    case Config::model( Config::P, 5 ):
                                                                                    case Config::model( Config::P, 6 ):
                                                                                    case Config::model( Config::P, 7 ):  
                                                                                    case Config::model( Config::N, 1 ):

                                                                                    case Config::model( Config::PR, 1 ): 
                                                                                                                        return 3000;
                                                                                    default:                  
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        default:
                                                                                                                        return 3000;
                                                                                      };
                                                                                  };
                                                                                };

  // Only P2 has different parameters
  static constexpr bool servoOnCat2(Config::MODEL const id)
                                                                                {
                                                                                  switch(id){
                                                                                    case Config::model( Config::P, 3 ):
                                                                                    case Config::model( Config::P, 4 ):
                                                                                    case Config::model( Config::P, 6 ):
                                                                                    case Config::model( Config::P, 8 ):
                                                                                    case Config::model( Config::P, 9 ):
                                                                                    case Config::model( Config::N, 1 ):
                                                                                    case Config::model( Config::N, 3 ):
                                                                                    case Config::model( Config::N, 4 ):
                                                                                    // N6 should have been changed, but tech swapped the TC's.
                                                                                    case Config::model( Config::N, 9 ):
                                                                                    case Config::model( Config::N, 10 ):

                                                                                    case Config::model( Config::PR, 1 ): 
                                                                                                                      return true;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::M:
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                                      return true;
                                                                                        default:
                                                                                                                      return false;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr bool cat1OnTC1_7(Config::MODEL const id)                     
                                                                                { 
                                                                                  switch(id){
                                                                                    case Config::model( Config::P, 3 ):
                                                                                    case Config::model( Config::P, 4 ):
                                                                                    case Config::model( Config::P, 6 ):
                                                                                    case Config::model( Config::P, 8 ):
                                                                                    case Config::model( Config::P, 9 ):
                                                                                    case Config::model( Config::N, 1 ):
                                                                                    case Config::model( Config::N, 4 ):
                                                                                    case Config::model( Config::N, 10 ):

                                                                                    case Config::model( Config::PR, 1 ): 
                                                                                                                      return false;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::M:
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                                      return false;
                                                                                        default:
                                                                                                                      return true;
                                                                                    };
                                                                                  };
                                                                                };
  static constexpr bool drumBackTC1_7(Config::MODEL const id)
                                                                                { 
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                                          return true;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::M:
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                                          return true;
                                                                                        default:
                                                                                                                          return false;
                                                                                      };
                                                                                  };
                                                                                };
  //  Cat Limiter
  //  Outputs the air set point
  static constexpr int catSetPointF(Config::MODEL const id)                     { switch(id){
                                                                                    case Config::model( Config::P, 1 ):  return 750;
                                                                                    case Config::model( Config::P, 2 ):  return 725;
                                                                                    case Config::model( Config::P, 3 ):  
                                                                                        return Constants::enableAuxHeater(id) ? 670 : 750;
                                                                                    case Config::model( Config::P, 4 ):  return 750;
                                                                                    case Config::model( Config::P, 5 ):
                                                                                    case Config::model( Config::P, 7 ):
                                                                                      return Constants::enableAuxHeater(id) ? 575 : 700;
                                                                                    case Config::model( Config::P, 6 ):
                                                                                    case Config::model( Config::N, 1 ):

                                                                                    case Config::model( Config::PR, 1 ):
                                                                                    default:
                                                                                      return Constants::enableAuxHeater(id) ? 625 : 700;
                                                                                  };
                                                                                }; 
  static constexpr int catHtrRoastTempThresholdF(Config::MODEL const id)        {return 250;};
  static constexpr int catHtrPreheatAdjustF(Config::MODEL const id)             { switch(id){
                                                                                    case Config::model( Config::P, 1 ):   return 0;
                                                                                    case Config::model( Config::P, 2 ):   return -100;
                                                                                    case Config::model( Config::P, 3 ):   return 0;
                                                                                    case Config::model( Config::P, 4 ):   return 0;

                                                                                    case Config::model( Config::PR, 1 ):  return 0;
                                                                                    default:                              return 0;
                                                                                  };
                                                                                };
  static constexpr int defaultCatHtrTempF(Config::MODEL const id)               {return Constants::catSetPointF(id);};
  static constexpr int roastCatSetPointF(Config::MODEL const id)                {return Constants::catSetPointF(id);};

  static constexpr bool bypassIsBlocked(Config::MODEL const id)                 { switch (id){
                                                                                    case Config::model( Config::P, 2 ):
                                                                                    case Config::model( Config::P, 4 ): 
                                                                                                                          return false;
                                                                                    case Config::model( Config::P, 1 ):
                                                                                    case Config::model( Config::P, 5 ):
                                                                                    case Config::model( Config::P, 3 ):
                                                                                    case Config::model( Config::P, 6 ):
                                                                                    case Config::model( Config::P, 7 ):
                                                                                    case Config::model( Config::N, 1 ):

                                                                                    case Config::model( Config::PR, 1 ):
                                                                                    default:                              
                                                                                                                          return true;
                                                                                  };
                                                                                };

  static constexpr int RO_CATSP_ADJUSTF(Config::MODEL const id)                 {return 200 - 32;};
  static constexpr int CAT_PID_Kp(Config::MODEL const id)                       {return 1000;};
  static constexpr int CAT_PID_Ki(Config::MODEL const id)                       {return 50;};
  static constexpr int CAT_PID_Kd(Config::MODEL const id)                       {return 1000;};
  
  static constexpr int tempMaxBlowerMaxF(Config::MODEL const id)                {return 545;};

  static constexpr int tempMaxBlowerMinF(Config::MODEL const id)                {
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                                          return 525;
                                                                                    default:
                                                                                     switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                                          return 525;
                                                                                        default:
                                                                                                                          return 500;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int tempMaxBlowerDeltaF(Config::MODEL const id)              {return 80 + Constants::catTC4p25inchInsertion(id) ? 70 : 0;};
  // Blower limiter, blower set points
  static constexpr int tempBlowerLimiterSetptF(Config::MODEL const id)          {return 500;};
  static constexpr int tempMinBlowerF(Config::MODEL const id)                   {return 400;};
  // cat set points from blower limiter
  static constexpr int tempBlowerLimiterMinF(Config::MODEL const id)            {return 525;};
  static constexpr int tempBlowerLimiterMaxF(Config::MODEL const id)            { switch(id){
                                                                                    case Config::model( Config::P, 5 ):
                                                                                    case Config::model( Config::P, 1 ):

                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                              return 750;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                        default:
                                                                                                              return 750;
                                                                                      };
                                                                                  };
                                                                                };


  static constexpr int BLOWER_PID_Kp(Config::MODEL const id)                    {return 10000; };
  static constexpr int BLOWER_PID_Ki(Config::MODEL const id)                    {return 50; };
  static constexpr int BLOWER_PID_Kd(Config::MODEL const id)                    {return 10000; };


  //  Roast limiter
  //  Outputs the aux set points
  //  PWM (0-1000) drives the VFD
  static constexpr int tempMaxRoastF(Config::MODEL const id)                    {return 600;};
  static constexpr int tempMinRoastF(Config::MODEL const id)                    {return 400;};

  static constexpr int tempBoostAuxF(Config::MODEL const id)                    { switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                        return 25;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:

                                                                                        case Config::PS:
                                                                                        case Config::NS:
                                                                                        case Config::S:
                                                                                        case Config::PY:
                                                                                        case Config::NY:
                                                                                        case Config::Y:
                                                                                                        return 25;
                                                                                        default:
                                                                                                        return 0;;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int tempDeltaAuxF(Config::MODEL const id)                    {return 170 ;};

  /* Inlet PID setpoint so the 97% roast-ready / bypass-exit gate is 525 F. */
  static constexpr float tempInletTargetC(Config::MODEL const id)                {return Units::degFtoC(525.0f) / 0.97f ;};
  
  static constexpr int preheatInletBoostF(Config::MODEL const id)               {return 20;};
  
  static constexpr int tempMaxInletF(Config::MODEL const id)                    { switch(id){
                                                                                   // case Config::model( Config::PS, 10 ):
                                                                                   //    return 590;
                                                                                   default:
                                                                                      return 600;
                                                                                   };
                                                                                };

  static constexpr int tempMaxAuxMaxF(Config::MODEL const id)                   { 
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                    return 565 + Constants::tempBoostAuxF(id);
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:

                                                                                        case Config::PS:
                                                                                        case Config::NS:
                                                                                        case Config::S:
                                                                                        case Config::PY:
                                                                                        case Config::NY:
                                                                                        case Config::Y:
                                                                                                        return 565 + Constants::tempBoostAuxF(id);
                                                                                        default:
                                                                                                        return 565;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int tempMaxAuxMinF(Config::MODEL const id)                   { 
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                        return 500 + Constants::tempBoostAuxF(id);
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                        return 500 + Constants::tempBoostAuxF(id);
                                                                                        default:
                                                                                                        return 525;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int tempMaxAuxDeltaF(Config::MODEL const id)                 { 
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                        return 105 + Constants::tempBoostAuxF(id);
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                        return 105 + Constants::tempBoostAuxF(id);
                                                                                        default:
                                                                                                        return 185;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int tempMinAuxF(Config::MODEL const id)                      {return tempMaxAuxMinF(id) + tempBoostAuxF(id);};
   
  static constexpr bool roastLimiterControlsAuxTgt(Config::MODEL const id)      { 
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                        return false;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::N:
                                                                                        case Config::M:
                                                                                                        return true;
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                        default:
                                                                                                        return false;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int defaultAuxCutOffDeltaF(Config::MODEL const id)           {return 25;};

  static constexpr int preheatMaxTempRoastAboveRoastTempF(Config::MODEL const id)
                                                                                {return 125;};
  static constexpr int roastLimiterPreheatOutOffset(Config::MODEL const id)     { 
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                        return 0;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                        return 0;
                                                                                        default:
                                                                                                        return 0;
                                                                                       };
                                                                                  };
                                                                                };


  static constexpr float blowerCFMratioToV1( Config::MODEL const id)            {
                                                                                  switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                        return 15.2/12.2;
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        default:
                                                                                                        return 1.0;
                                                                                       };
                                                                                  };
                                                                                }

  static constexpr int ROAST_PID_Kp(Config::MODEL const id)                     {
                                                                                  switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PS:
                                                                                        default:
                                                                                                        return 500000;
                                                                                       };
                                                                                  };
                                                                                };
  static constexpr int ROAST_PID_Ki(Config::MODEL const id)                     { 
                                                                                  switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        default:
                                                                                                        return 500;
                                                                                       };
                                                                                  };
                                                                                };

  static constexpr int ROAST_PID_Kd(Config::MODEL const id)                     { 
                                                                                  switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        default:
                                                                                                                        return 0;
                                                                                      };
                                                                                  };
                                                                                };

                                                                                // Set to zero to disable feed forward
                                                                                // NOTE: Feedforward only for Q and beyond (for now)
  static constexpr int roastFeedForwardDefaultKff(Config::MODEL const id)       { switch(id){
                                                                                    default:                  
                                                                                      switch( Config::seriesFromID(id) ){
                                                                                        default:
                                                                                                              return 2000000;
                                                                                      };
                                                                                  };
                                                                                };

  static constexpr bool roastFeedForwardEnable(Config::MODEL const id)          { return false;};
  static constexpr int roastFeedForwardLookAheadSecs(Config::MODEL const id)    { return 30;};
  static constexpr int roastFFoffset(Config::MODEL const id)                    { return 0;};


  static constexpr bool defaultRoastUsesRearDrumTempSensor(Config::MODEL const id)
                                                                                { switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                    default:                  
                                                                                      switch( Config::seriesFromID(id) ){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                        default:
                                                                                                              return false;
                                                                                      };
                                                                                  };
                                                                                };
  
  //  Aux controller *** This is for roast only
  static constexpr bool enableAuxHeater(Config::MODEL const id)                 { switch(id)
                                                                                  {
                                                                                    case Config::model( Config::P, 2 ):
                                                                                    case Config::model( Config::P, 4 ):   return false;
                                                                                    default: 
                                                                                      switch( Config::seriesFromID(id) ){
                                                                                        case Config::PS:
                                                                                        case Config::NS:
                                                                                        case Config::S:
                                                                                        case Config::PY:
                                                                                        case Config::NY:
                                                                                        case Config::Y:
                                                                                                                return false;
                                                                                      default:
                                                                                                                return true;
                                                                                    };                             
                                                                                                                        
                                                                                  };
                                                                                };

  static constexpr unsigned int averageHistorySize(Config::MODEL const id)      {return 4; };
  static constexpr unsigned int averageFilterSize(Config::MODEL const id)       {return 2; };

  static constexpr bool blowerReplacesCatTc(Config::MODEL const id)             { return enableAuxHeater(id); };  // likely to always be the case
  static constexpr int AUX_PID_Kp(Config::MODEL const id)                       {return 40000;};
  static constexpr int AUX_PID_Ki(Config::MODEL const id)                       {return  1000;};
  static constexpr int AUX_PID_Kd(Config::MODEL const id)                       {return 20000;};

  static constexpr int AUX_PID_ROAST_Kp(Config::MODEL const id)                 {return  5000;};
  
  //  Cooler Blower Speeds
  static constexpr int COOLER_BLOWER_FAST_PWM(Config::MODEL const id)           {
                                                                                  switch( Config::seriesFromID(id) ){
                                                                                    default:
                                                                                      return 950;
                                                                                  };
                                                                                };

  /* Fast setpoint when Enable PWM Driver for Exhaust Blower is on.
     Cool dither adds 25, so the log alternates 600 and 625. */
  static constexpr int COOLER_BLOWER_PWM_DRIVE_FAST_PWM(Config::MODEL const id) {return 600;};
  
  static constexpr int COOLER_BLOWER_FLOW_REVERSAL_COMP_PWM(Config::MODEL const id) {return 600; };
  
  static constexpr int COOLER_BLOWER_IDLE_PWM(Config::MODEL const id)           {return 1;};
  static constexpr int COOLER_BLOWER_SLOW_PWM(Config::MODEL const id)           {return Constants::negativePressureBlower(id) ? 100 : 200;};
  static constexpr int COOLER_BLOWER_OFF_PWM(Config::MODEL const id)            {return 0;};
  static constexpr int COOLER_BLOWER_PH_PWM(Config::MODEL const id)             {
                                                                                  switch( Config::seriesFromID(id) ){
                                                                                    case Config::PS:
                                                                                    case Config::NS:
                                                                                    case Config::S:
                                                                                    case Config::PY:
                                                                                    case Config::NY:
                                                                                    case Config::Y:
                                                                                    default:
                                                                                                          return 300; 
                                                                                  };

                                                                                };

  static constexpr int COOLER_BLOWER_ROAST_PWM(Config::MODEL const id)                                { return 300;};
  static constexpr int COOLER_BLOWER_ROAST_SLOW_MAIN_BLOWER_COMP_PWM(Config::MODEL const id)          { return 750;};
  
  static constexpr float CoolerTemperatureTargetAmbientOffsetC(Config::MODEL const id)                {return Units::deltaFtoC(130);} 
  static constexpr float CoolerTemperatureFixedTargetC(Config::MODEL const id)                        {return Units::degFtoC(140);} 

  static constexpr int beanFrontTempASTDelayS(Config::MODEL const id)           {return 180;};
  static constexpr float beanFrontTempASTRoastErrLimit(Config::MODEL const id)  {return Units::deltaFtoC(25);};
  static constexpr float minTempC(Config::MODEL const id)                       {return Units::degFtoC(39);};

  
  // ------------------------------------------------------------------------------------------------------
  //
  //  Bean management constants, including bean load, drop, cool, and bean exit plus wave
  //
  //
  //  Bean Handler Status (when available)
  enum BeanHandlerStatus {
    BH_IS_OPEN    = 0,
    BH_IS_UNKNOWN = 1,
    BH_IS_CLOSED  = 2,
    BH_IS_BOTH    = 3,
    BH_IS_ERROR   = 4,
  };

  static constexpr BeanHandlerStatus beanHandlerStatus( bool const closedFlag, bool const openFlag = false ){
    if(        openFlag && !closedFlag ){
      return BH_IS_OPEN;
    }else if( !openFlag &&  closedFlag ){
      return BH_IS_CLOSED;
    }else if( !openFlag && !closedFlag ){
      return BH_IS_UNKNOWN;
    }else if(  openFlag &&  closedFlag ){
      return BH_IS_BOTH;
    };
    return BH_IS_ERROR;
  };
  static constexpr BeanHandlerStatus bhStatus( bool const closedFlag, bool const openFlag = false){ 
    return beanHandlerStatus( openFlag, closedFlag );
  };

  //  Bean Load mechanism
  //    beanLoadV1 is All Pro E with the China Stepper motors using EZQuad & Arduino
  //    beanLoadV2 is All motion EZ23 using the BWC design bean loader //    (Peter's design)
  //    beanLoadV3 is All motion EZ17 using the BWC design bean loader //    (Peter's design)
  //    beanLoadV4 is Pneumatic: permanent electromagnet "flap" between hopper and butterfly valve
  //    beanLoadv6 is Pyra, includes

  enum beanLoadVersion {
      BL_V1_ALLPROE,
      BL_V2_ALL_MOTION_EZ23,
      BL_V3_ALL_MOTION_EZ17,
      BL_V4_PNEUMATIC,
      BL_V5_PNEUMATIC_R,
      BL_V6_PYRA_STEPPER,
      BL_V7_SR1_MAIN_BOARD_STEPPER,
  };
  static constexpr beanLoadVersion beanLoadVersionNr(Config::MODEL const id)
                                                                            { 
                                                                              switch(Config::seriesFromID(id)){
                                                                                case Config::PS:
                                                                                case Config::NS:
                                                                                case Config::S:
                                                                                case Config::PY:
                                                                                case Config::NY:
                                                                                case Config::Y:
                                                                                default:
                                                                                  if( Config::sr1Bd() )
                                                                                  {
                                                                                                                  return  BL_V7_SR1_MAIN_BOARD_STEPPER;
                                                                                  }else
                                                                                  {
                                                                                                                  return BL_V6_PYRA_STEPPER;
                                                                                  };
                                                                           };
                                                                             
                                                                            };

  static constexpr bool hopperPresentState(Config::MODEL const id)  { 
                                                                        switch(id){
                                                                        default:
                                                                             switch(Config::seriesFromID(id)){
                                                                                  default:
                                                                                                    return false;
                                                                             };
                                                                         };
                                                                    };
  static constexpr int BEAN_LOAD_MAIN_BLOWER_PWM(Config::MODEL const id) {  return 100; } // Set the desired main blower PWM value for the bean load phase
  static constexpr int BEAN_LOAD_OPEN_TIME_S(Config::MODEL const id)  { switch( Constants::beanLoadVersionNr(id) ){
                                                                          // this tells us we are Pyra!!!;
                                                                          case BL_V6_PYRA_STEPPER:    
                                                                          case BL_V4_PNEUMATIC:
                                                                          default:
                                                                            // We want 10 seconds open of valve and flap
                                                                            // together. It takes 2 seconds after butterfly
                                                                            // valve opened before flap is opened
                                                                            return 12;
                                                                        }
                                                                      };

  static constexpr bool beanLoadNoOpenSensor(Config::MODEL const id)  { switch (Config::seriesFromID(id)) {
                                                                          case Config::R:
                                                                            return true;
                                                                          default:        
                                                                            return false;
                                                                        }
                                                                      };

  //  Bean Drop Timing & control

  enum beanDropVersion {
    BD_V1_PA_LINEAR_ACTUATOR,
    BD_V2_PNEUMATIC,
    BD_V3_PA_LINEAR_ACTUATOR,
    BD_V4_PNEUMATIC_SENSORS,
    BD_V5_PNEUMATIC_SENSORS_R,
    BD_V6_TEMPERATURE_SENSOR_R,
    BD_V7_PYRA_EVT,
    BD_V8_SR1_MAIN_BOARD_STEPPER,
  };

  static constexpr int beanDropVersionNr(Config::MODEL const id)    {
                                                                      switch(id){
                                                                        default:
                                                                          switch(Config::seriesFromID(id)){
                                                                            case Config::PY:
                                                                            case Config::NY:
                                                                            case Config::Y:
                                                                            case Config::PS:
                                                                            case Config::NS:
                                                                            case Config::S:
                                                                            default:
                                                                              if( Config::sr1Bd() )
                                                                              {
                                                                                return BD_V8_SR1_MAIN_BOARD_STEPPER;
                                                                              }
                                                                              else
                                                                              {
                                                                                return BD_V7_PYRA_EVT;
                                                                              }

                                                                          };
                                                                      };
                                                                    };
  static constexpr bool beanDropTemperatureSensor(Config::MODEL const id)  {
                                                                      switch(beanDropVersionNr(id)){
                                                                          case BD_V1_PA_LINEAR_ACTUATOR:
                                                                          case BD_V2_PNEUMATIC:
                                                                          case BD_V3_PA_LINEAR_ACTUATOR:
                                                                          case BD_V4_PNEUMATIC_SENSORS:
                                                                          case BD_V5_PNEUMATIC_SENSORS_R:
                                                                                                        return false;
                                                                          case BD_V6_TEMPERATURE_SENSOR_R:
                                                                          case BD_V7_PYRA_EVT:
                                                                          default:
                                                                                                        return true;
                                                                      };
                                                                    };

  static constexpr uint32_t beanDropPuffLength_ms(Config::MODEL const id)  { 
                                                                      switch(id){ 
                                                                        default: 
                                                                        switch(Config::seriesFromID(id)){
                                                                          case Config::PQ:
                                                                          case Config::Q:                 
                                                                          case Config::PR:
                                                                          case Config::R:
                                                                          case Config::M:                 
                                                                                                          return 500;   // mS
                                                                          default:                        
                                                                                                          return 0;     // not present
                                                                        };
                                                                      };
                                                                    };


  static constexpr uint32_t sensorDrainLength_ms(Config::MODEL const id)  { return (2*60*1000); };
  static constexpr uint32_t solenoidSettleTime_ms(Config::MODEL const id) { return 500; };

private:
  static const int _BeanDropOpenTimeUpS               {5};
  static_assert(_BeanDropOpenTimeUpS > 4, "");
public:
  static constexpr int BeanDropOpenTimeUpS(Config::MODEL const id)                {return _BeanDropOpenTimeUpS;};

  static constexpr int BeanDropOpenDurationS(Config::MODEL const id)              { 
                                                                                    switch(id){ 
                                                                                      default: 
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PY:
                                                                                        case Config::NY:
                                                                                        case Config::Y:
                                                                                        case Config::PS:
                                                                                        case Config::NS:
                                                                                        case Config::S:
                                                                                                                        return 7;
                                                                                        case Config::PQ:
                                                                                        case Config::Q:                 
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                        case Config::M:                 
                                                                                                                        return 39;
                                                                                        default:                        
                                                                                                                        return 0;
                                                                                      };
                                                                                    };
                                                                                  }
  static constexpr int BeanDropCloseTimeUpS(Config::MODEL const id)               {return BeanDropOpenTimeUpS(id) + BeanDropOpenDurationS(id);};
  static constexpr int BeanDropHotBeansMinS(Config::MODEL const id)               {return 60;}; // minimum roast duration (s) for the beans to be hot enough
                                                                                                // for the beanDrop to depend on the beanCoolerTC to determine
                                                                                                // if the beanDrop is opening, RFW-419

  // Bean Cool 
 
  static constexpr int BeanCoolingTimeoutWarningTwoSeconds(Config::MODEL const id )    {return 7 * 60 + 45;};
  static constexpr int BeanCoolingTimeoutWarningOneSeconds(Config::MODEL const id )    {return 6 * 60 + 45;};
  static constexpr int BeanCoolingTimeoutCriticalSeconds(Config::MODEL const id )      {return 8 * 60 + 45;};

  static constexpr int minCoolingTime(Config::MODEL const id )                    {return 4 * 60 - 25;};
  static constexpr int durationInTrayS(Config::MODEL const id)                    {return 7 * 60 + 0  - 25; };
  static constexpr int testModeDurationInTrayS(Config::MODEL const id)            {return 1;};
  static constexpr bool enableTempBasedCoolTermination(Config::MODEL const id)    {return false;};

  //  Bean Exit
  static constexpr int BeanExitOpenDurationS(Config::MODEL const id)              {return 35;};
  static constexpr int BeanExitMoveDurationS(Config::MODEL const id)              {return 1;};
  
  // coolTransitionsDurationsS includes all bean drop and bean exit time, but not the "cool" time
  static constexpr int coolTransitionsDurationsS(Config::MODEL const id)          {return BeanDropOpenTimeUpS(id) +
                                                                                    BeanDropOpenDurationS(id) +
                                                                                    BeanExitOpenDurationS(id);};

  //  Stop the cooler-agitator 5 seconds before opening the bean-exit. See RFW-116.                                                                                  
  static constexpr int coolingAgitatorStopTimeS(Config::MODEL const id)             { return  BeanExitOpenDurationS(id) + 
                                                                                              coolingAgitatorSettleDurationDownS(id); };
  static constexpr int coolingAgitatorSettleDurationDownS(Config::MODEL const id)   { return 5;};

  static constexpr int motorSimpleMaxOnSpeed(Config::MODEL const id)             { return 1000; };

  //  All motion constants ---------------------
  //----------------------------------------------------------------------------------------------------------------------------


  enum beanExitVersion {
      BX_V1_ALL_MOTION_EZ17,
      BX_V2_ALL_MOTION_EZ23,
      BX_V3_SERVO,
      BX_V4_ALL_MOTION_EZ23,
      BX_V5_ALL_MOTION_EZ23,
      BX_V6_ALL_MOTION_EZ23,
      BX_V7_PNEUMATIC,
      BX_V8_PNEUMATIC_Q,
      BX_V9_PNEUMATIC_R,
      BX_V10_PNEUMATIC_R,
      BX_NO_EXIT,
  };
  // Bean exit model selection
  static constexpr beanExitVersion beanExitVersionNr(Config::MODEL const id)   {switch(id){
                                                                                  case Config::model( Config::PR, 1 ):  return BX_V8_PNEUMATIC_Q;
                                                                                  case Config::model( Config::R, 259 ):  return BX_V10_PNEUMATIC_R;

                                                                                  default:
                                                                                    switch(Config::seriesFromID(id)){
                                                                                      case Config::PQ:
                                                                                      case Config::Q:
                                                                                                                        return BX_V8_PNEUMATIC_Q;
                                                                                      case Config::PR:
                                                                                      case Config::R:
                                                                                                                        return ( Config::roasterNumberFromID(id) >= 310 ) ? 
                                                                                                                                BX_V10_PNEUMATIC_R : BX_V9_PNEUMATIC_R;
                                                                                      case Config::PY:
                                                                                      case Config::NY:
                                                                                      case Config::Y:
                                                                                      case Config::PS:
                                                                                      case Config::NS:
                                                                                      case Config::S:
                                                                                                                        return BX_NO_EXIT;
                                                                                      default:
                                                                                                                        return BX_V9_PNEUMATIC_R;
                                                                                    };
                                                                                  };
                                                                                };

  static constexpr bool beanExitPneumatic(Config::MODEL const id)               {return BX_V7_PNEUMATIC       == beanExitVersionNr(id);};
  static constexpr bool beanExitPneumaticQ(Config::MODEL const id)              {return BX_V8_PNEUMATIC_Q     == beanExitVersionNr(id);};

  //----------------------------------------------------------------------------------------------------------------------------

  static constexpr int beanExitSteps(Config::MODEL const id)                    {return 21500;};  //nominal steps between open and close for Bean Exit Door
  static constexpr int beanExitStepMarginPercent(Config::MODEL const id)        {return id >= Config::model( Config::P, 3 ) ? 20 : 10;};
  // This appears to be non-functional in the EZHR23ENHC controller. I used it successfully in the EZHR17
  static constexpr bool BEAN_EXIT_INVERT(Config::MODEL const id)                {return true;}; // if true, change 
                                                                  // direction that is 
                                                                  // considered positive

  static constexpr int beanExitClosePosition(Config::MODEL const id)            {switch(Constants::beanExitVersionNr(id)){
                                                                                  // 256 microsteps per full step. Each full step is 10 mils
                                                                                  // We need to return the number of microsteps to move
                                                                                  case 4:   return -(256 * 200) / 10;   // 200 mils
                                                                                  case 5:   return -(256 * 469);        // 120,000 uSteps from Jeremiah
                                                                                  case 6:   return -(256 * 625);        // 160,000 uSteps from Jeremiah
                                                                                  default:  return 0;
                                                                                  };
                                                                                }; 

  static constexpr bool beanExitRepetitiveClose(Config::MODEL const id)         {return false;};
  static constexpr float beanExitOpenSafeTempF(Config::MODEL const id)          {return 200;};
  static constexpr float beanExitOpenIdealTempF(Config::MODEL const id)         {return 100;};
  static constexpr float beanCoolerFullTempF(Config::MODEL const id)            {return 100;};
  // ------------------------------------------------------------------------------------------------------
  static constexpr int TEMP_MARGIN_ROAST_TEMP_SP(Config::MODEL const id)        {return 100;};  // 3 degree C

  static constexpr int roastReadyMaxDeltaF(Config::MODEL const id)              {return 5;};
  static constexpr bool roastReadyMaxDeltaFcuttoffEnabled(Config::MODEL const id) {return true;};
  static constexpr float roastReadyMaxSafeDeltaF(Config::MODEL const id)        {return 15;};
  static constexpr int defaultpreheatTargetF(Config::MODEL const id)            {return 250;};
  static constexpr int minPreheatTargetF(Config::MODEL const id)                {return 200;};
  //!TODO: change this back to 400
  static constexpr float maxSafePreheatDrumF(Config::MODEL const id)            {return 900;}; 

  static constexpr int VFD_maxFreq(Config::MODEL const id)                      {return 60 * 10;};
  static constexpr int VFD_fullFreq(Config::MODEL const id)                     {
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                      return (Constants::VFD_maxFreq(id) * 35) / 32;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                          return (Constants::VFD_maxFreq(id) * 35) / 32;
                                                                                        default:
                                                                                          return Constants::VFD_maxFreq(id);
                                                                                      };
                                                                                  };
                                                                                };

  static constexpr int VFD_convertFreq(Config::MODEL const id, int freq)        {
                                                                                    switch(id){
                                                                                      case Config::model( Config::PR, 1 ):
                                                                                        return (freq * 35) / 32;
                                                                                      default:
                                                                                        switch(Config::seriesFromID(id)){
                                                                                          case Config::PR:
                                                                                          case Config::R:
                                                                                            return (freq * 35) / 32;
                                                                                          default:
                                                                                            return freq;
                                                                                        };
                                                                                    };
                                                                                  }

  static constexpr int VFD_FREQ_NOM(Config::MODEL const id)                     {return 40 * 10;};
  static constexpr int VFD_FREQ_READY(Config::MODEL const id)                   {
                                                                                  switch(Config::seriesFromID(id)){
                                                                                    case Config::PS:
                                                                                    default:
                                                                                      return 1;
                                                                                  }
                                                                                };
  static constexpr int VFD_FREQ_MSLOW(Config::MODEL const id)                   {return 30 * 10;};
  static constexpr int VFD_FREQ_FULL(Config::MODEL const id)                    {return 45 * 10;};
  static constexpr int VFD_FREQ_BEAN_DROP(Config::MODEL const id)               
                                                                                {
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                                return 30 * 10;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                                return 30 * 10;
                                                                                        case Config::PY:
                                                                                        case Config::Y:
                                                                                        case Config::PS:
                                                                                        case Config::S:
                                                                                                                return Constants::CO_START_VFD_PWM(id);
                                                                                        default:
                                                                                                                return (Constants::negativePressureBlower(id) ? 40 : 40) * 10;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int VFD_FREQ_BEAN_EXIT(Config::MODEL const id)               {
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                                  return 20 * 10;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PQ:
                                                                                        case Config::Q:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                                  return 20 * 10;
                                                                                        case Config::PY:
                                                                                        case Config::Y:
                                                                                        case Config::PS:
                                                                                        case Config::S:
                                                                                                                  return Constants::CO_START_VFD_PWM(id);
                                                                                        default:
                                                                                                                  return (Constants::negativePressureBlower(id) ? 40 : 40) * 10;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int VFD_FREQ_COOL(Config::MODEL const id)                    {
                                                                                  switch(Config::seriesFromID(id)){
                                                                                    case Config::PS:
                                                                                    default:
                                                                                      return 1;
                                                                                  };

                                                                                };
  static constexpr int VFD_FREQ_ERROR(Config::MODEL const id)                   {return 40 * 10;};
  static constexpr int VFDStatusExtFault(Config::MODEL const id)                {return 7;};
  
 // ----------------------------------------------------------------------------------------------------
  //
  //  Main Blower Motor Controllers (VFD)
  //
  //    V1 is the Eaton DC1 Controller
  //    V2 is Automation Direct GS1 Contrller
  //
  enum MAIN_BLOWER_VFDS { 
    MAIN_VFD_UNKNOWN,
    MAIN_VFD_V1_EATON_DC1,
    MAIN_VFD_V2_AUTO_GS1,
    MAIN_PWM_PYRA,
  };

  static constexpr int mainBlowerVFDVersion(Config::MODEL const id) 
                                                                                { switch (id){
                                                                                    case Config::model( Config::P, 7 ):          return Constants::MAIN_VFD_V2_AUTO_GS1;
                                                                                    default: 
                                                                                      switch (Config::seriesFromID(id)) { 
                                                                                              case Config::P:  
                                                                                              case Config::N: 
                                                                                              case Config::M:         
                                                                                                                      return Constants::MAIN_VFD_V1_EATON_DC1;
                                                                                              case Config::PQ:
                                                                                              case Config::Q:         
                                                                                              case Config::PR:
                                                                                              case Config::R:         
                                                                                                                      return Constants::MAIN_VFD_V2_AUTO_GS1;
                                                                                              case Config::PY:
                                                                                              case Config::NY:
                                                                                              case Config::Y:
                                                                                              case Config::PS:
                                                                                              case Config::NS:
                                                                                              case Config::S:
                                                                                                                      return Constants::MAIN_PWM_PYRA;
                                                                                              default:
                                                                                                                      return Constants::MAIN_VFD_UNKNOWN;
                                                                                      };
                                                                                    };
                                                                                };

  enum MB_VERBOSE_FLAG {
      VERBOSE_QUIET=0, 
      VERBOSE_BLOWER=1,
      VERBOSE_AGITATOR=2,
      VERBOSE_WATLOW=4
  };

  static constexpr int gs1VerboseMessages(Config::MODEL const id)               {return (VERBOSE_QUIET); };

  static constexpr bool mainBlowerAllowReverse(Config::MODEL const id)          {return false; }    //lab test conditions only

  static constexpr int mbPacketGap_uS(Config::MODEL const id)                   {return 10000;};   // forced idle between packets

  static constexpr bool reverseGS1MainBlowerDirection(Config::MODEL const id)
                                                                                { switch (id){
                                                                                    default: 
                                                                                      switch (Config::seriesFromID(id)) { 
                                                                                              case Config::P:
                                                                                              case Config::N:
                                                                                              case Config::M:
                                                                                              case Config::PQ:
                                                                                              case Config::Q:
                                                                                                                      return true;
                                                                                              case Config::PR:
                                                                                              case Config::R:
                                                                                              default:
                                                                                                                      return false;
                                                                                      };
                                                                                    };
                                                                                };

  static constexpr bool reverseGS1DrumAgitatorDirection(Config::MODEL const id)
                                                                                { switch (id){
                                                                                    default: 
                                                                                      switch (Config::seriesFromID(id)) { 
                                                                                              case Config::P:
                                                                                              case Config::N:
                                                                                              case Config::M:
                                                                                              case Config::PQ:
                                                                                              case Config::Q:
                                                                                                                      return true;
                                                                                              case Config::PR:
                                                                                              case Config::R:
                                                                                              default:
                                                                                                                      return false;
                                                                                      };
                                                                                    };
                                                                                }
  // ----------------------------------------------------------------------------------------------------
  //
  //  Drum Agitator Controllers (Direct or VFD)
  //
  //
  enum DRUM_AGITATOR_CTLS {
      DRUMCTL_UNKNOWN, 
      V1_SWITCH_IS_REVERSING_RELAY,
      V2_REVERSING_DC_CONTROLLER,
      V3_REVERSING_AC_TWO_ENABLES,
      V4_AUTODIRECTGS1_VFD,
      V5_BINARY,
  };

  static int drumAgitatorISenseVal(Config::MODEL const id)        { 
                                                                              if (Config::sr1MainBdC1plus()){
                                                                                return 0; 
                                                                              }
                                                                              switch (id)
                                                                              {
                                                                                 case Config::model( Config::PS, 3 ): 
                                                                                 case Config::model( Config::PS, 100 ): 
                                                                                 case Config::model( Config::PS, 10 ):   
                                                                                 case Config::model( Config::PS, 5 ):   
                                                                                 case Config::model( Config::PS, 4 ):   
                                                                                 case Config::model( Config::PS, 9 ):   
                                                                                   return 0;
                                                                                 default: 
                                                                                   return 1;
                                                                              }
                                                                            };

  static constexpr int drumAgitatorCTLVersion(Config::MODEL const id)           { switch (id)
                                                                                  {
                                                                                    default: 
                                                                                      switch (Config::seriesFromID(id)) {
                                                                                        case Config::PS:
                                                                                                            return Constants::V5_BINARY;
                                                                                        default:
                                                                                                            return Constants::DRUMCTL_UNKNOWN;
                                                                                    };
                                                                                  };
                                                                                };

  // P6 has the first AC motor, this assumes that going forward

  static constexpr int DRUM_AGITATOR_FAST_PWM(Config::MODEL const id)           { switch (id) {
                                                                                    case Config::model( Config::P, 2 ):  return 812;
                                                                                    default:                  return 1000;
                                                                                  };
                                                                                };
  static constexpr int DRUM_AGITATOR_SLOW_PWM(Config::MODEL const id)           { switch (id) {
                                                                                    case Config::model( Config::P, 2 ):   return 812;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)) {
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                        default:
                                                                                                                          return 400;
                                                                                      };
                                                                                  };
                                                                                };
 
  static constexpr int DRUM_AGITATOR_OFF_PWM(Config::MODEL const id)            {return 0;};

  //  Bar-top drum agitator stepper (SR1 main board) defaults.
  //  TIM13 ARR on the 90 MHz timer clock. 8438 counts is 80 RPM.
  static constexpr uint32_t drumAgitatorBarStopDefaultPeriod(Config::MODEL const id)     {return 8438;};
  static constexpr uint16_t drumAgitatorBarStopDefaultMicrostep(Config::MODEL const id)  {return 8;};

  //  Drum Agitator
  // leave in the capability, but always invert the drum agitator pwm, like all of the hw pwm's.
  static constexpr bool drumAgitatorInvert(Config::MODEL const id)              
                       {return (V2_REVERSING_DC_CONTROLLER != drumAgitatorCTLVersion(id)); };
  static constexpr int DrumAgitatorThermostat(Config::MODEL const id)           { switch(Config::seriesFromID(id))  {
                                                                                        case Config::R:
                                                                                                                          return true;
                                                                                        default:
                                                                                                                          return false;
                                                                                  };
                                                                                };


  // these two constants are only used by the VFD version(s), initially only GS1
  // we have the 14/13 adjustment for (P)R series, that's because the v2 uses the
  // inline drive rather than right angle, has a chain drive that has the 14/13 ratio for the pulleys
  static constexpr int drumAgitatorSpeedRatio_Hz(Config::MODEL const id, uint32_t FreqHzX10)
                                                                                {
                                                                                  switch(Config::seriesFromID(id)){
                                                                                    case Config::PR:
                                                                                    case Config::R:
                                                                                      return ((FreqHzX10  * 14) / 13);
                                                                                    case Config::Q:
                                                                                    case Config::PQ:
                                                                                    default:
                                                                                      return FreqHzX10;
                                                                                  };
                                                                                };

  static constexpr float mainBlowerFreqFromRpm_Hz(Config::MODEL const id, uint32_t rpm, uint32_t mbBaseFreq, uint32_t mbBaseRpm)
                                                                                  {
                                                                                    switch(Config::seriesFromID(id)){
                                                                                      case Config::PR:
                                                                                      case Config::R:
                                                                                        return (((float)rpm * mbBaseFreq)/mbBaseRpm) + 0.5;
                                                                                      case Config::Q:
                                                                                      case Config::PQ:
                                                                                      default:
                                                                                        return (((float)rpm * mbBaseFreq*35)/(mbBaseRpm*32)) + 0.5;
                                                                                    };
                                                                                  };


  static constexpr int mainBlowerSetSpeed_Hz(Config::MODEL const id, uint32_t setSpeed)
                                                                                    {
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                          return int((((float)setSpeed * 32)/35) + 0.5);
                                                                                        case Config::Q:
                                                                                        case Config::PQ:
                                                                                        default:
                                                                                          return setSpeed;



                                                                                      };
                                                                                    };

  static constexpr int mainBlowerDecelTimex10(Config::MODEL const id)
                                                                                  {
                                                                                    switch(Config::seriesFromID(id)){
                                                                                      case Config::PR:
                                                                                      case Config::R:
                                                                                        return 100;
                                                                                      case Config::Q:
                                                                                      case Config::PQ:
                                                                                      default:
                                                                                        return 50;
                                                                                    };
                                                                                  };


  static constexpr int drumAgitatorSpeedLimit(Config::MODEL const id)           {return 100 * 10;};

  //Current nameplate value of drum-agitator
  static constexpr int drumAgitatorFullCurrentA(Config::MODEL const id)         {
                                                                                  switch(Config::seriesFromID(id)){
                                                                                    case Config::PR:
                                                                                    case Config::R:
                                                                                      // Nameplate value of v2 is 0.78A. But GS1 supports the
                                                                                      // the minimum value of 1.26A
                                                                                      return 13;   // 1.3A
                                                                                    default:
                                                                                      return 19;  // 1.9A
                                                                                  };
                                                                                };

  // ----------------------------------------------------------------------------------------------------
  //
  //  Watlow Inputs, implemented at release PQ
  //
  //
  static constexpr int watlowChannels(Config::MODEL const id) 
  {
    switch(id){
      case Config::model( Config::PQ, 3 ):
      case Config::model( Config::PR, 1 ):
                                return 2;
      default:
        switch (Config::seriesFromID(id))
        {
          case Config::PQ:
          case Config::Q:
                                return 2;
          default:            
                                return 0;
        };
    };
  };

  // ----------------------------------------------------------------------------------------------------
  //
  //  I2C Inputs 
  //
  //
  static constexpr bool i2cAvailable(Config::MODEL const id) 
  {
    switch(id){
      case Config::model( Config::PQ, 3 ):
      case Config::model( Config::PR, 1 ):
                                return true;
      default:
        switch (Config::seriesFromID(id))
              {
           case Config::PQ:
           case Config::Q:     
           case Config::PR:
           case Config::R:     
                                return true;
           default:            
                                return false;
        };
    };
  };

  static constexpr bool i2cDebugVerbose(Config::MODEL const id) { return false; };

  static constexpr bool logMainBlowerVFD(Config::MODEL const id) {return (mainBlowerVFDVersion(id) == MAIN_VFD_V2_AUTO_GS1); };
  static constexpr bool logDrumAgiatorVFD(Config::MODEL const id) {return (drumAgitatorCTLVersion(id) == V4_AUTODIRECTGS1_VFD); };

  static constexpr bool logDrumAgitatorStepperStatus(Config::MODEL const id){
                                                                              if (Config::sr1MainBdC1plus()){
                                                                                return true; 
                                                                              }  
                                                                              return false;  
                                                                            };  

  // ----------------------------------------------------------------------------------------------------
  // Note the "const" vars are here for the static_asserts since it appears that the compiler
  // doesn't 

  static constexpr bool newScrubberDuct(Config::MODEL const id)                 {
                                                                                      switch(id){
                                                                                        case Config::model( Config::P, 8 ):
                                                                                        case Config::model( Config::P, 9 ):
                                                                                        case Config::model( Config::P, 10 ):
                                                                                                                  return true;
                                                                                        default:
                                                                                          switch(Config::seriesFromID(id)){
                                                                                            case Config::N:
                                                                                            case Config::M:
                                                                                            case Config::Q:
                                                                                            case Config::PQ:
                                                                                            case Config::PR:
                                                                                            case Config::R:
                                                                                                                  return true;
                                                                                            default:
                                                                                                                  return false;
                                                                                          };
                                                                                  };
                                                                                };

  static constexpr int maxAltitudeForvfd(Config::MODEL const id)                {return 4000;};
private:
  static constexpr int vfdMaxRoast(Config::MODEL const id)                      {return Constants::mileHighRoasting(id) ? Constants::VFD_maxFreq(id) : 55 * 10;};

public:
  static constexpr int rampvfdMaxPreheat(Config::MODEL const id)                {
                                                                                  switch(Config::seriesFromID(id)){
                                                                                    case Config::NY:
                                                                                    case Config::PY:
                                                                                    case Config::Y:
                                                                                    case Config::NS:
                                                                                    case Config::PS:
                                                                                    case Config::S:
                                                                                      return 70 * 10;
                                                                                    default:
                                                                                      return 50 * 10;
                                                                                  };
                                                                                }
  static constexpr int noRampvfdMaxPreheat(Config::MODEL const id)              {
                                                                                  switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::R:
                                                                                        case Config::PR:
                                                                                          return 30 * 10;
                                                                                        case Config::NY:
                                                                                        case Config::PY:
                                                                                        case Config::Y:
                                                                                        case Config::NS:
                                                                                        case Config::PS:
                                                                                        case Config::S:
                                                                                          return 50 * 10;
                                                                                        default:
                                                                                          return (Constants::newScrubberDuct(id)  ? 40 : 55) * 10;
                                                                                      };
                                                                                  };
                                                                                }

  static constexpr int roastLimiterMidPWM(Config::MODEL const id)               {                                                                              
                                                                                  switch(Config::seriesFromID(id)){
                                                                                    case Config::NY:
                                                                                    case Config::PY:
                                                                                    case Config::Y:
                                                                                    case Config::NS:
                                                                                    case Config::PS:
                                                                                    case Config::S:
                                                                                                              return Constants::RO_VFD_MIN_FREQ(id);
                                                                                    default:
                                                                                                              return 400;
                                                                                  };
                                                                                };
  static constexpr int roastLimiterPreheatMidPWM(Config::MODEL const id)        {
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                              return 1000;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::Q:
                                                                                        case Config::PQ:
                                                                                        case Config::R:
                                                                                        case Config::PR:
                                                                                                              return 1000;
                                                                                        default:
                                                                                                              return 400;
                                                                                      };
                                                                                  };
                                                                                };
  static constexpr int roastLimiterBlowerMidPWM(Config::MODEL const id)         {return 0;};
  static constexpr int useRoastLimiterMidFix(Config::MODEL const id)            {
                                                                                  switch(id){
                                                                                    case Config::model( Config::PR, 1 ):
                                                                                                              return true;
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::M:
                                                                                        case Config::Q:
                                                                                        case Config::PQ:
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                              return true;
                                                                                        default:
                                                                                                              return false;
                                                                                      };
                                                                                  };
                                                                                };


  // Constants for the vfd speed computation expressions
  // These are as const rather than constexpr so we can use the static_assert
  // For some reason, the static_assert doesn't interpret the constexpr as a constant?
  // Idea is to not expose const, only constexpr so that there is consistent usage
  // and allows floats and other types of variables to be handled

  // ST_ROAST Roast state
  static constexpr int RO_VFD_MIN_PWM(Config::MODEL const id)                   {return Constants::roastLimiterMidPWM(id);};
  static constexpr int RO_VFD_MIN_FREQ(Config::MODEL const id)                  {
                                                                                  switch(Config::seriesFromID(id)){
                                                                                    case Config::Y:
                                                                                    case Config::PY:
                                                                                    case Config::PS:
                                                                                    case Config::S:
                                                                                      //30%
                                                                                      return 300;
                                                                                    default:
                                                                                      //20%
                                                                                      return 20 * 10;
                                                                                  }
                                                                                };
  static constexpr int RO_VFD_MAX_PWM(Config::MODEL const id)                   {
                                                                                  switch(Config::seriesFromID(id)){
                                                                                    case Config::Y:
                                                                                    case Config::PY:
                                                                                    case Config::S:
                                                                                      //100%
                                                                                      return 1000;
                                                                                    case Config::PS:
                                                                                      return 1000;
                                                                                    default:
                                                                                      return 1000;
                                                                                  }
                                                                                };
  static constexpr int RO_VFD_MAX_FREQ(Config::MODEL const id, int const alt)   {return Constants::computedVfdMaxRoast(id, alt);};

  // ST_COOL Cool state
  static constexpr int CO_START_VFD_PWM(Config::MODEL const id)                   {
                                                                                  switch(Config::seriesFromID(id)){
                                                                                    case Config::Y:
                                                                                    case Config::PY:
                                                                                    case Config::PS:
                                                                                    case Config::S:
                                                                                      return 500;
                                                                                    default:
                                                                                      return 200;
                                                                                  }
                                                                                }
  static constexpr int COOL_IN_DRUM_BLOWER_PWM()                                { return 800; } /* run main blower at 80% */

  /* Main blower command is percent x10. 1000 is full scale, 100 is 10%. */
  static constexpr int COOL_ENTRY_MAIN_BLOWER_PWM(Config::MODEL const id)       { return 1000; };
  static constexpr int COOL_EXIT_MAIN_BLOWER_PWM(Config::MODEL const id)        { return 100; };
  /* Seconds from ST_COOL entry until COOLING_COMPLETE. Bean drop sits inside this window. */
  static constexpr int coolStateDurationS(Config::MODEL const id)               { return 4 * 60; };

  // bypass
  static constexpr bool useBypassForRoast(Config::MODEL const id)               {return false;};
  static constexpr bool useBypassForPreheat(Config::MODEL const id)             {return true;};
  static constexpr int bypassMaxOpen(Config::MODEL const id)                    {return 1000;};
  static constexpr bool bypassResetCommandTimeoutEnable(Config::MODEL const id) {return false;};
  static constexpr int bypassTempSettleS(Config::MODEL const id)                {return 60 * 2;};
  //Main blower speed change before roast ready
  static constexpr int MAIN_BLOWER_SPEED_BEFORE_ROAST_READY(Config::MODEL const id) {return 100;};
  static constexpr int MAIN_BLOWER_SPD_RR_TIME_S(Config::MODEL const id) {return 15;}; 
  

#if 0
private:
  // ST_PREHEAT Preheat state
  static const int _PH_VFD_FREQ_AT_PWM_0            {30 * 10};
  static const int _PH_VFD_MID_PWM_VALUE            {_diverterMaxPWM};
  static const int _PH_VFD_FREQ_AT_PWM_1000         {_vfdMaxPreheat};
  static const int _PH_VFD_FREQ_AT_PWM_MID          {_PH_VFD_FREQ_AT_PWM_1000};
  static_assert((_PH_VFD_MID_PWM_VALUE > 0) && (_PH_VFD_MID_PWM_VALUE < 1000), "_PH_VFD_PWM_VALUE not within range");
  static_assert((_PH_VFD_FREQ_AT_PWM_MID >= _PH_VFD_FREQ_AT_PWM_0) && (_PH_VFD_FREQ_AT_PWM_MID <= _PH_VFD_FREQ_AT_PWM_1000),
      "_PH_VFD_FREQ_AT_PWM_MID not within bounds");
public:
#endif

  static constexpr int MAIN_BLOWER_STARTUP_SPEED(Config::MODEL const id)        {return 100;}; 
  static constexpr int PH_MAIN_BLOWER_MIN_SPEED(Config::MODEL const id)         {return 1;}; 
  /*
    Preheat main blower speed command (percent x10). BodineMotor maps
    this through its min/max window to a PWM duty:
      duty = (Max - Min) * cmd / 1000 + Min,   Min 200, Max 600.
    975 gives duty 590, about 4500 RPM (MbHz * 3 = shaft RPM).
  */
  static constexpr int PH_MAIN_BLOWER_SPEED(Config::MODEL const id)             {return 975;};
  static constexpr int PH_VFD_MIN_PWM(Config::MODEL const id)                   {return Constants::useBypassForPreheat(id) ? 200 : 0;};
  static constexpr int ramp_PH_VFD_MIN_FREQ(Config::MODEL const id)             {return 20 * 10;};
  static constexpr int noRamp_PH_VFD_MIN_FREQ(Config::MODEL const id)           {return 30 * 10;};
  static constexpr int PH_VFD_MAX_PWM(Config::MODEL const id)                   {return roastLimiterPreheatMidPWM(id);};
  //  This has moved to Options class
  //  static constexpr int PH_VFD_MAX_FREQ(Config::MODEL const id)                  {return Constants::vfdMaxPreheat(id);};
#if 0
private:
  // ST_PREHEAT Preheat state && roast ready
  static const int _RR_VFD_FREQ_AT_PWM_0            {20 * 10};
  static const int _RR_VFD_MID_PWM_VALUE            {_diverterMaxPWM};
  static const int _RR_VFD_FREQ_AT_PWM_1000         {_vfdMaxPreheat};
  static const int _RR_VFD_FREQ_AT_PWM_MID          {_RR_VFD_FREQ_AT_PWM_1000};
  static_assert((_RR_VFD_MID_PWM_VALUE > 0) && (_RR_VFD_MID_PWM_VALUE < 1000), "_RR_VFD_PWM_VALUE not within range");
  static_assert((_RR_VFD_FREQ_AT_PWM_MID >= _RR_VFD_FREQ_AT_PWM_0) && (_RR_VFD_FREQ_AT_PWM_MID <= _RR_VFD_FREQ_AT_PWM_1000),
      "_RR_VFD_FREQ_AT_PWM_MID not within bounds");
public:
#endif
  static constexpr int RR_VFD_MIN_PWM(Config::MODEL const id)                   {return Constants::useBypassForPreheat(id) ? 200 : 0;};
  static constexpr int RR_VFD_MIN_FREQ(Config::MODEL const id)                  {return 20 * 10;};
  static constexpr int RR_VFD_MAX_PWM(Config::MODEL const id)                   {return roastLimiterPreheatMidPWM(id);};
//  This has moved to Options class
//  static constexpr int RR_VFD_MAX_FREQ(Config::MODEL const id)                  {return Constants::vfdMaxPreheat(id);};

#if 0
private:
  // ST_ROAST in manual mode
  static const int _MAN_VFD_FREQ_AT_PWM_0            {30 * 10};
  static const int _MAN_VFD_MID_PWM_VALUE            {999};
  static const int _MAN_VFD_FREQ_AT_PWM_1000         {_vfdMaxRoast};
  static const int _MAN_VFD_FREQ_AT_PWM_MID          {_MAN_VFD_FREQ_AT_PWM_1000};
  static_assert((_MAN_VFD_MID_PWM_VALUE > 0) && (_MAN_VFD_MID_PWM_VALUE < 1000), "_MAN_VFD_PWM_VALUE not within range");
  static_assert((_MAN_VFD_FREQ_AT_PWM_MID >= _MAN_VFD_FREQ_AT_PWM_0) && (_MAN_VFD_FREQ_AT_PWM_MID <= _MAN_VFD_FREQ_AT_PWM_1000),
      "_MAN_VFD_FREQ_AT_PWM_MID not within bounds");
public:
#endif
  static constexpr int MAN_VFD_MIN_PWM(Config::MODEL const id)                  {return 0;};
  static constexpr int MAN_VFD_MIN_FREQ(Config::MODEL const id)                 {return 30 * 10;};
  static constexpr int MAN_VFD_MAX_PWM(Config::MODEL const id)                  {return 999;};
  static constexpr int MAN_VFD_MAX_FREQ(Config::MODEL const id, int const alt)  {return Constants::computedVfdMaxRoast(id, alt);};

  static constexpr int VFDctlUpdateSeconds(Config::MODEL const id)              {return 1;};
  // -----------------------------------------------------------------------
  // Preheat

  static constexpr bool useBottomDrumForRoastReady(Config::MODEL const id)      {return true;};

  static constexpr bool rampPreheatDisableDefault(Config::MODEL const id)       {
                                                                                  switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::P:
                                                                                        case Config::N:
                                                                                        case Config::M:
                                                                                        case Config::R:
                                                                                        case Config::PR:
                                                                                                              return true;
                                                                                        case Config::Q:
                                                                                        case Config::PQ:
                                                                                        default:
                                                                                                              return false;
                                                                                    };
                                                                                  };
                                                                                };

  // static constexpr bool beanConfirmationEnableDefault(Config::MODEL const id)   {
  //                                                                                 switch(id){
  //                                                                                   default:
  //                                                                                     switch(Config::seriesFromID(id)){
  //                                                                                       default:
  //                                                                                                             return true;
  //                                                                                   };
  //                                                                                 };
  //                                                                               };

  static constexpr bool useDeltaFanForExhaust( Config::MODEL const id )
                                                                      { 
                                                                        switch (id){
                                                                           case Config::model( Config::PS, 5 ):
                                                                            return true;
                                                                           default:
                                                                            return false;
                                                                        };
                                                                      };
  static constexpr bool doubleBldcExhaustEnableDefault( Config::MODEL const id) 
                                                                      {
                                                                        switch(id){
                                                                          default:
                                                                            switch(Config::seriesFromID(id)){
                                                                              case Config::PS:
                                                                                  return ( Config::roasterNumberFromID(id) >= 12 );
                                                                              default:
                                                                                  return false;
                                                                          };
                                                                        };
                                                                      };

  static constexpr int beanConfirmationTimeout_s(Config::MODEL const id)        { return  1 * 60; };  // one minute
  static constexpr int preheatTimeout_s(Config::MODEL const id)                 { return 60 * 10; };  // 10 minutes
  static constexpr int preheatTimeoutMax_s(Config::MODEL const id)                 { return 60 * 60; };  // 60 minutes
  static constexpr int genericPreheatTimeout_s(Config::MODEL const id)           { return 80 * 60; };  // 80 minutes

  static constexpr int preheatRoastCurveTimeoutMillis()                         { return 300 * 1000; }; // 5 minutes in milliseconds

  static constexpr float preheatTargetDeltaF(Config::MODEL const id)            {return 50;};
  static constexpr int rampWaitMinTempF(Config::MODEL const id)                 {return 1;};  // take this out with a low value....
  static constexpr int rampStartTempOffsetF(Config::MODEL const id)             {return 10;};
  static constexpr int noRampStartTempOffsetF(Config::MODEL const id)           {return 5;};



  // preheat ramp timing and estimates, based on desired preheat time as seen on M series
  // Constants here, computatin moved to Options class
  static constexpr float noRampPreheatRateOfRiseCperSecond(Config::MODEL const id){return Units::deltaFtoC(350 - 93) / (16 * 60 );};
  static constexpr float rampPreheatRateOfRiseCperSecond(Config::MODEL const id){
                                                                                  switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::PR:
                                                                                        case Config::R:
                                                                                                          //return Units::deltaFtoC(380 - 86) / (24 * 60 );
                                                                                                          return Units::deltaFtoC(381 - 70) / (24 * 60 );
                                                                                        default:
                                                                                                          return Units::deltaFtoC(350 - 86) / (24 * 60 );
                                                                                    }
                                                                                  }
                                                                                }
  static constexpr bool alwaysUseRampPreheatFormula(Config::MODEL const id)     {
                                                                                  switch(id){
                                                                                    default:
                                                                                      switch(Config::seriesFromID(id)){
                                                                                        case Config::N:
                                                                                        case Config::M:
                                                                                                              return true;
                                                                                        default:
                                                                                                              return false;
                                                                                    }
                                                                                  }
                                                                                }

  // Use an example Q cooling during preheat to get a rough number
  static constexpr float coolingRateDuringPreheat(Config::MODEL const id)       {return Units::deltaFtoC(int((373.1 - 340.8) + 0.5))
                                                                                  / (4 * 60 + 21);}; 

  static constexpr int defaultPreheatRampWaitSeconds(Config::MODEL const id)    {return 120;}; // 2 minutes
  static constexpr int preheatRampCatchUpDelayS(Config::MODEL const id)         {return 60;};
  // ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

  // Former manifest constants. NO MORE!!!
  static constexpr bool logRoastSettings(Config::MODEL const id)                  {return false;};
  static constexpr bool logRoasterInterpolation(Config::MODEL const id)           {return false;};
  static constexpr bool doRoasterInterpolation(Config::MODEL const id)            {return true;};
  static constexpr bool logTempSensorErrors(Config::MODEL const id)               {return false;};
  static constexpr bool doDebugLog(Config::MODEL const id)                        {return true;};

  static constexpr int airCutOffDeltaC(Config::MODEL const id)                    {return 50;};

  static constexpr bool logPid(Config::MODEL const id)                            {switch (id){
                                                                                    case Config::model( Config::PS, 4 ):
                                                                                      return true;
                                                                                    default:                  
                                                                                      return false;
                                                                                    };
                                                                                  };  

  static constexpr bool logPidPutty(Config::MODEL const id)                       {return false;};
  static constexpr bool logDerr(Config::MODEL const id)                           {return false;};

  static constexpr bool logHostSerialErrors(Config::MODEL const id)               {return true;};

  static constexpr int numAdamChannels(Config::MODEL const id)                    {switch (id){
                                                                                    case Config::model( Config::P, 1 ):
                                                                                    case Config::model( Config::P, 2 ):
                                                                                    case Config::model( Config::P, 3 ):
                                                                                    case Config::model( Config::P, 4 ):
                                                                                    case Config::model( Config::P, 5 ):
                                                                                    case Config::model( Config::P, 6 ):
                                                                                    case Config::model( Config::P, 7 ):
                                                                                    case Config::model( Config::N, 1 ):
                                                                                    default:                  return 8;
                                                                                    };
                                                                                  };

  static constexpr int numTcChannels(Config::MODEL const id)                      {switch (Config::seriesFromID(id)){
                                                                                    case Config::Q:
                                                                                    case Config::PQ:
                                                                                      return numAdamChannels(id);
                                                                                    case Config::R:
                                                                                    case Config::PR:
                                                                                      return 12;
                                                                                    default:
                                                                                      return 0;
                                                                                    };
                                                                                  };

  static constexpr int maxManualOutput(Config::MODEL const id)                    {return 900;};

  static constexpr bool noBeanExitCommandsIfFailure(Config::MODEL const id)       {return false;};

  static constexpr bool coolerBlowerExternalDriverPWM(Config::MODEL const id)     {
                                                                                    switch (id)
                                                                                    {
                                                                                      case Config::model( Config::PS, 4 ):
                                                                                      case Config::model( Config::PS, 5 ):
                                                                                        return true;
                                                                                      default:
                                                                                        return false;
                                                                                    };
                                                                                  };

  static constexpr bool coolerBlowerOnAtBeanExitOpen(Config::MODEL const id)      {return false;};

  // static constexpr bool coolerBlowerInvert(Config::MODEL const id)                { switch(id){
  //                                                                                   case Config::model( Config::P, 1 ):
  //                                                                                   case Config::model( Config::PQ, 3 ):
  //                                                                                   case Config::model( Config::PR, 1 ):
  //                                                                                                             return true;
  //                                                                                   default:
  //                                                                                     switch (Config::seriesFromID(id))
  //                                                                                     {
  //                                                                                        case Config::PQ:
  //                                                                                        case Config::Q:      
  //                                                                                        case Config::PR:
  //                                                                                        case Config::R:      
  //                                                                                                             return true;
  //                                                                                        default:
  //                                                                                                             return false;
  //                                                                                     };
  //                                                                                   };
  //                                                                                 };

  //
  // Roast consistancy
  static constexpr bool clampErrThresholdF(Config::MODEL const id)                {return 2;};
  static constexpr bool clampErrHysteresis(Config::MODEL const id)                {return 3;};
  static constexpr int roastTimeoutCoolerFanOn_s(Config::MODEL const id)          { return 5 * 60; };  // 5 minutes
  // Ron's test
  static constexpr bool shortCoolerTest(Config::MODEL const id)                   {return false;};
  static constexpr bool negativePressureBlower(Config::MODEL const id)            
                                                                                  { switch(id){
                                                                                      case Config::model( Config::P, 7 ):
                                                                                      case Config::model( Config::P, 8 ):
                                                                                      case Config::model( Config::P, 9 ):
                                                                                      case Config::model( Config::M, 18 ):
                                                                                                                return true;
                                                                                      default:                  
                                                                                        switch( Config::seriesFromID(id) ){
                                                                                          case Config::PQ:
                                                                                          case Config::Q:
                                                                                          case Config::PR:
                                                                                          case Config::R:

                                                                                          case Config::NY:
                                                                                          case Config::PY:
                                                                                          case Config::Y:
                                                                                          case Config::NS:
                                                                                          case Config::PS:
                                                                                          case Config::S:
                                                                                                                return true;

                                                                                          default:
                                                                                                                return false;
                                                                                        };
                                                                                    };
                                                                                  };
  // Translate a range of (x1, x2) to a range of (y1, y2)                                                                                
  static inline constexpr int pwmInterpolate(int x1, int y1, int x2, int y2, int pwm)    
                                                                                  { if (pwm <= x1) {return y1;} else
                                                                                    if (pwm >= x2) {return y2;};
                                                                                    return y1 + ((pwm - x1) * (y2 - y1)) / (x2 - x1);
                                                                                  };

  static inline constexpr float fOfDrumAndFront ( 
                                                  float drumC,
                                                  float beanFrontC,
                                                  int   drumW       = 1,
                                                  int   beanFrontW  = 0
                                                )                                 {
                                                                                    int denom = drumW * drumW + beanFrontW * beanFrontW;  
                                                                                    return sqrt(  (float(drumW * drumW)           * drumC * drumC 
                                                                                                +  float(beanFrontW * beanFrontW) * beanFrontC * beanFrontC) 
                                                                                                / float(denom) );
                                                                                  };

  static constexpr bool useFofDrumAndFront(Config::MODEL const id)                {return false;};

  // static constexpr float expectedFallingTempDiffF(Config::MODEL const id)         {return 150;}; // Min Temp Drop expected during loading
  static constexpr float expectedFallingTempDiffF(Config::MODEL const id)         {return 10;}; // Min Temp Drop expected during loading
  static constexpr int drumEmptyAlarmTickS(Config::MODEL const id)                {return ( 60 * 4 ) - 2; };

  static constexpr bool beanExitRecalInRoast(Config::MODEL const id)              { switch(id){
                                                                                    default:
                                                                                      switch (Config::seriesFromID(id))
                                                                                      {
                                                                                        case Config::P:
                                                                                        case Config::N:
                                                                                        case Config::M:
                                                                                                              return true;
                                                                                         case Config::PQ:
                                                                                         case Config::Q:      
                                                                                         case Config::PR:
                                                                                         case Config::R:      
                                                                                         default:
                                                                                                              return false;
                                                                                      };
                                                                                    };
                                                                                  };
  static constexpr bool mileHighRoasting(Config::MODEL const id)                  { switch (id){
                                                                                      case Config::model( Config::Q, 80 ): 
                                                                                      case Config::model( Config::Q, 90 ): 
                                                                                      case Config::model( Config::N, 10 ):
                                                                                      case Config::model( Config::M, 23 ):
                                                                                      // M22, Q96, Q127 from RFW-41
                                                                                      case Config::model( Config::M, 22 ):
                                                                                      case Config::model( Config::Q, 96 ):
                                                                                      case Config::model( Config::Q, 127 ):
                                                                                      // Q133 & M28 request add 10/13 to RFW-41
                                                                                      case Config::model( Config::Q, 133 ):
                                                                                      case Config::model( Config::M, 28):
                                                                                      // Q138 from RFW-44
                                                                                      case Config::model( Config::M, 138):
                                                                                      // Q137 from RFW-45
                                                                                      case Config::model( Config::M, 137):
                                                                                        return true;
                                                                                      default:
                                                                                        return false;
                                                                                    };
                                                                                  };


  static constexpr bool catTC4p25inchInsertion(Config::MODEL const id)            { return false && (Config::M == Config::seriesFromID(id)); };

  static constexpr float turnAroundThresholdC(Config::MODEL const id)             { return 0.1; };

  static constexpr bool useStandbyState(Config::MODEL const id)                   { switch(id){
                                                                                      default:
                                                                                        switch (Config::seriesFromID(id))
                                                                                        {
                                                                                           case Config::PQ:
                                                                                           case Config::Q:
                                                                                           case Config::PR:
                                                                                           case Config::R:
                                                                                                                return true;
                                                                                           default:
                                                                                                                return false;
                                                                                        };
                                                                                    };
                                                                                  };
  static constexpr int roasterProtocolVersion(Config::MODEL const id)             {return 1;};
  static constexpr int roasterAPIversion(Config::MODEL const id)                  {return 14;};

  static constexpr int timedInitialFallingSeconds(Config::MODEL const id)         
                                                                                  { switch(id){
                                                                                    default:
                                                                                      switch (Config::seriesFromID(id))
                                                                                      {
                                                                                         default:
                                                                                                              return 45;
                                                                                      };
                                                                                    };
                                                                                  };
  static constexpr int maxAirToCatDeltaF(Config::MODEL const id)                  {return 150;};
  static constexpr bool haltOnAitToCatDeltaF(Config::MODEL const id)              { switch(id){
                                                                                    default:
                                                                                      switch (Config::seriesFromID(id))
                                                                                      {
                                                                                         case Config::PQ:
                                                                                         case Config::Q:      
                                                                                         case Config::PR:
                                                                                         case Config::R:      
                                                                                                              return false;
                                                                                         default:
                                                                                                              return false;
                                                                                      };
                                                                                    };
                                                                                  };
  static constexpr int auxMaxSafetyTempF(Config::MODEL const id)                  { return 650; };
  static constexpr bool delayAuxMaxRoastPWM(Config::MODEL const id)               { switch(id){
                                                                                    default:
                                                                                      switch (Config::seriesFromID(id))
                                                                                      {
                                                                                         case Config::PQ:
                                                                                         case Config::Q:      
                                                                                         case Config::PR:
                                                                                         case Config::R:      
                                                                                                              return true;
                                                                                         default:
                                                                                                              return false;
                                                                                      };
                                                                                    };
                                                                                  };
  static constexpr bool noAuxduringDrop(Config::MODEL const id)                   { switch(id){
                                                                                    default:
                                                                                      switch (Config::seriesFromID(id))
                                                                                      {
                                                                                         case Config::PQ:
                                                                                         case Config::Q:      
                                                                                         case Config::PR:
                                                                                         case Config::R:      
                                                                                                              return false;
                                                                                         default:
                                                                                                              return false;
                                                                                      };
                                                                                    };
                                                                                  };

  static constexpr bool invertBellyDropForQ(Config::MODEL const id)               { switch(id){
                                                                                        case Config::model( Config::PQ, 1 ): 
                                                                                        case Config::model( Config::PQ, 2 ): 
                                                                                                                  return false;
                                                                                        default:
                                                                                          switch (Config::seriesFromID(id))
                                                                                          {
                                                                                             case Config::PQ:
                                                                                             case Config::Q:      
                                                                                             case Config::PR:
                                                                                             case Config::R:      
                                                                                                                  return true;
                                                                                             default:
                                                                                                                  return false;
                                                                                          };
                                                                                        };
                                                                                    };

  static constexpr int limitedPreheatRoastSetPtSeconds(Config::MODEL const id)      {return 30; };
  static constexpr bool limitedPreheatRoastSetPt(Config::MODEL const id)            {return true; };

  static constexpr bool useRearBeanProbeDuringPreheat(Config::MODEL const id)       {return false;};

  static constexpr bool suppressRoastCurve(Config::MODEL const id)                  { switch(id){
                                                                                        case Config::model( Config::PQ, 1 ): 
                                                                                        //case Config::model( Config::Q, 50 ):
                                                                                                                  return true;
                                                                                        default:
                                                                                          switch (Config::seriesFromID(id))
                                                                                          {
                                                                                             default:
                                                                                                                  return false;
                                                                                          };
                                                                                        };
                                                                                    };


  static constexpr bool chamberTempAvailable(Config::MODEL const id)                {return false;};

#if 0
  static constexpr bool chaffTempAvailable(Config::MODEL const id)
                                                                                    { switch(id){
                                                                                        default:
                                                                                          switch (Config::seriesFromID(id))
                                                                                          {
                                                                                            case Config::P:
                                                                                            case Config::N:
                                                                                            case Config::M:
                                                                                                                  return false;
                                                                                            default:
                                                                                                                  return true;
                                                                                          };
                                                                                        };
                                                                                    };
#else
  static constexpr bool chaffTempAvailable(Config::MODEL const id)                  {return false;};
#endif

static constexpr bool ChaffElevatorNormallyClosed(Config::MODEL const id)           { switch(Config::seriesFromID(id)){
                                                                                        case Config::PR:
                                                                                          return false;
                                                                                        case Config::R:
                                                                                        default:
                                                                                          return true;
                                                                                      }
                                                                                    }

  static constexpr bool supportSelfTest(Config::MODEL const id)                 { switch(Config::seriesFromID(id)){
                                                                                      case Config::PQ:
                                                                                      case Config::Q:
                                                                                      case Config::PR:
                                                                                      case Config::R:
                                                                                          return true;
                                                                                      default:
                                                                                          return false;
                                                                                      };
                                                                                    };


  static constexpr bool permitBackToBackRoasts(Config::MODEL const id)              { switch(id){
                                                                                        default:
                                                                                          switch (Config::seriesFromID(id))
                                                                                          {
                                                                                            case Config::P:
                                                                                            case Config::N:
                                                                                            case Config::M:
                                                                                                                  return false;
                                                                                            default:
                                                                                                                  return true;
                                                                                          };
                                                                                        };
                                                                                    };
  static constexpr bool defaultBackToBackRoasts(Config::MODEL const id)             {return false;};


  static constexpr bool allowRampPreheat(Config::MODEL const id)                    { switch(id)
                                                                                      {
                                                                                        default:
                                                                                          switch (Config::seriesFromID(id))
                                                                                          {
                                                                                            case Config::P:
                                                                                            case Config::N:
                                                                                            case Config::M:
                                                                                            case Config::PR:
                                                                                            case Config::R:
                                                                                                                  return false;
                                                                                            default:
                                                                                                                  return true;
                                                                                          }
                                                                                      }
                                                                                    };
  static constexpr bool enableWaterPumpControl(Config::MODEL const id)              { switch(id){
                                                                                        default:
                                                                                          switch (Config::seriesFromID(id))
                                                                                          {
                                                                                            case Config::P:
                                                                                            case Config::N:
                                                                                            case Config::M:
                                                                                                                  return true;
                                                                                            default:
                                                                                                                  return false;
                                                                                          };
                                                                                        };
                                                                                    };


  static constexpr bool enableActiveCoolInPreheat(Config::MODEL const id)           { switch(id){
                                                                                        default:
                                                                                          switch (Config::seriesFromID(id))
                                                                                          {
                                                                                            case Config::PR:
                                                                                            case Config::R:
                                                                                                                  return false;
                                                                                            default:
                                                                                                                  return true;
                                                                                          }
                                                                                      }
                                                                                    };

  static constexpr bool allowManualHeaterControl(Config::MODEL const id)            {
                                                                                      switch(id){
                                                                                        case Config::model( Config::PR, 6 ):
                                                                                        case Config::model( Config::PR, 50 ):
                                                                                        case Config::model( Config::PR, 51 ):
                                                                                        case Config::model( Config::PR, 52 ):
                                                                                          // PR53 at customer
                                                                                        case Config::model( Config::PR, 54 ):
                                                                                        case Config::model( Config::PR, 55 ):

                                                                                        case Config::model( Config::PS, 5):
                                                                                        case Config::model( Config::PS, 6):
                                                                                        case Config::model( Config::PS, 7):
                                                                                                                  return true;
                                                                                        default:
                                                                                          switch(Config::seriesFromID(id)){
                                                                                            case Config::PS:
                                                                                                                  return true;
                                                                                            default:
                                                                                                                  return false;
                                                                                          }
                                                                                      };
                                                                                    };

  static constexpr uint32_t beanSlideTravelDistanceForthStartDate(Config::MODEL const id)
                                                                                  { return 0x20250401; };
  static constexpr uint32_t beanSlideTravelDistanceForthStopDate(Config::MODEL const id)
                                                                                  { return 0x21001231; };

  static constexpr float strokeLengthMilliMeters(Config::MODEL const id)          { return (110.0f);/* same stroke length for both screw models */ };
static constexpr float leadScrewPitchMilliMeters(Config::MODEL const id)          {
                                                                                      switch(id)
                                                                                      {
                                                                                        case Config::model( Config::PS, 11):
                                                                                        case Config::model( Config::PS, 12):
                                                                                        case Config::model( Config::PS, 96):
                                                                                        case Config::model( Config::PS, 97):
                                                                                        case Config::model( Config::PS, 98):
                                                                                        // case Config::model( Config::PS, 99):
                                                                                        case Config::model( Config::PS, 100):
                                                                                        // case Config::model( Config::PS, 101):
                                                                                        case Config::model( Config::PS, 102):
                                                                                        case Config::model( Config::PS, 103):
                                                                                        {
                                                                                          return (8.0f);
                                                                                        }
                                                                                        default:
                                                                                        {
                                                                                          return
                                                                                           (  Config::getMfgDate() >= beanSlideTravelDistanceForthStartDate(id)
                                                                                              && Config::getMfgDate() <  beanSlideTravelDistanceForthStopDate(id)
                                                                                           )  ? (8.0f/* new pitch */) : (12.7f /* old pitch */);
                                                                                        }
                                                                                         
                                                                                      }
                                                                                    };

  static constexpr float beanSlideRevolutions(Config::MODEL const id)               {
                                                                                      return (strokeLengthMilliMeters(id) / leadScrewPitchMilliMeters(id));
                                                                                  };
  static constexpr int beanSlideMotorStepsPerRevolution                           { 200u };
  static constexpr float beanSlideFullStepsCount(Config::MODEL const id)          {
                                                                                      return beanSlideRevolutions(id) * beanSlideMotorStepsPerRevolution;
                                                                                  };
static constexpr float beanSlidePercentOverstep(Config::MODEL const id)          {
  /* percent overstep multiplier, example: 50% would be 1.5, 25% would be 1.25 , etc. */
                                                                                    return 1.027f;
                                                                                 };
  static constexpr int roastReadyCountsRequired(Config::MODEL const id)             { return 2; };

  static constexpr bool beanLoadFakeClosed(Config::MODEL const id)                  {switch(id){
                                                                                        default:
                                                                                          switch (Config::seriesFromID(id))
                                                                                          {
                                                                                            case Config::PR:
                                                                                                                  return Config::roasterNumberFromID(id) < 100;
                                                                                            default:
                                                                                                                  return false;
                                                                                          }
                                                                                      }
                                                                                    }
  static constexpr int safeCompressorPeriod_s(Config::MODEL const id)         {return 5 * 60;};
  static constexpr int safeCompressorOnTime_s(Config::MODEL const id)         {return 3 * 60;};


  //
  //  Pyra (S & Y series) hardware configuration (new requirements only, for existing mechanisms in this file, please add to those
  //
  //

  // (Drum) bypass
  //

  enum BypassVersion
  {
    Bypass_NotPresent,
    Bypass_v1_TicStepper,
    Bypass_v2_PyraOnOffStepper,
    Bypass_v3_PyraFullRangeStepper,

    NumBypassVersions,
  };

  static constexpr BypassVersion bypassHwVersion( Config::MODEL const id)     { switch(id)
                                                                                {
                                                                                  default:
                                                                                    switch (Config::seriesFromID(id))
                                                                                    {
                                                                                      case Config::PR:
                                                                                      case Config::R:
                                                                                                            return Bypass_v1_TicStepper;
                                                                                      case Config::NY:
                                                                                      case Config::PY:
                                                                                      case Config::Y:
                                                                                      case Config::NS:
                                                                                      case Config::PS:
                                                                                      case Config::S:
                                                                                                            return Bypass_v2_PyraOnOffStepper;
                                                                                       default:
                                                                                                            return Bypass_NotPresent;
                                                                                    };
                                                                                };
                                                                              };

  static constexpr bool useOnOffBypass( Config::MODEL const id)               { switch(id)
                                                                                {
                                                                                  default:
                                                                                    switch (Config::seriesFromID(id))
                                                                                    {
                                                                                      case Config::NY:
                                                                                      case Config::PY:
                                                                                      case Config::Y:
                                                                                      case Config::NS:
                                                                                      case Config::PS:
                                                                                      case Config::S:
                                                                                                            return true;
                                                                                       default:
                                                                                                            return false;
                                                                                    };
                                                                                };
                                                                              };

  static constexpr bool coolingTrayPresentIsTrue(Config::MODEL const id)       { return false; };
  static constexpr bool bucketPresentIsTrue(Config::MODEL const id)            { return false; };

#include "constantsHelper.h"

private:
  Constants() {};
};
