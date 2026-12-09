// ---------------------------------------------------------------------------
// coolerBlower.h
//
// Description: Cooler blower controller
//
// Created: 2020-12-15
// ---------------------------------------------------------------------------

#pragma once

#include "constants.h"
#include "motor.h"
#include "tachometer.h"
#include "hwPwm.h"
#include "highVoltage.h"
#include "nvStore.h"
#include "Motor-MCT8329a.h"

class CoolerBlower : public Motor , public Tachometer {
  public:

    //
    // Note, the high voltage is not needed because this code needs to work whether or not the
    // cooler blower is powered along with the heaters; not all have the rework. Leaving in the
    // hooks in case we need this in the future
    //
  
    CoolerBlower( MCT8329a_BldcDriver * coolerMotorDriver, MCT8329a_BldcDriver * secondCoolerMotorDriver = nullptr );

    CoolerBlower( HwPwm* hwPwm, HwPwm* hwPwmAlt, TIM_HandleTypeDef * const counterHandle, HighVoltage * const, Opto * powerDisabled, bool inverted = false );
    virtual ~CoolerBlower() {};

    Status initialize() { return Success; };
    //Setters
    Status setState(const State state, const int speed = 0 );
    Status setSpeed(const int speed);  //Speed is actually (duty cycle * 10)

    Status setState(const State state, const bool log ,const int speed = 0) {return setState(state, speed);};
    Status setSpeed(const int speed, const bool log)  {return setSpeed(speed); };


    //Getters

    float getPwm() {return _pwm;};

    //Each motor-rotation creates 2 pulses.
    bool  getRPM( float &rpm )
    { 
      rpm = 0;
      // Ignore tach noise if motor is powered off, RFW-277
      // rpm = ( _state == Motor::Off ) ? 0 : ((getTachFreq() * 60) / 2);
      return true;
    };

    int getFastPwm()
    {
      int32_t coolerBlowerFast = 0;
      g_nvStore->read( NvStore::Int_FastCoolerBlowerSpeed, coolerBlowerFast );
      return
          coolerBlowerFast == 0
          ? Constants::COOLER_BLOWER_FAST_PWM(Config::id())
          : coolerBlowerFast
          ;
    }

    int getFlowReversalCompPwm()
    {
      int32_t coolerBlowerFlowReversalComp = 0;
      g_nvStore->read( NvStore::Int_FlowReversalCompCoolerBlowerSpeed, coolerBlowerFlowReversalComp );
      return
          coolerBlowerFlowReversalComp == 0
          ? Constants::COOLER_BLOWER_FLOW_REVERSAL_COMP_PWM(Config::id())
          : coolerBlowerFlowReversalComp
          ;
    }
    char * name() {return "Cooler Blower";};

    bool isMotorHealthy() 
    { 
      if (_coolerDriver ){
        return _coolerDriver->isMotorHealthy(); 
      } 
      else {
        return true;
        // float rpm;
        // getRPM(rpm);
        //
        // // We can't determine a failure if the power is off
        // // or the fan is still transitioning to another speed
        // // return rpm > minAcceptableMotorRPM( _pwm )
        // //       || _powerDisabled->logic()
        // //       || _stateTick <= deltaDuration_s;
        // 
        // // quick workaround for nullptr _powerDisabled
        // return rpm > minAcceptableMotorRPM( _pwm )
        //       || _stateTick <= deltaDuration_s;
      }
    };

    void ISR() { tachISR();};
    void pollTask();

    static uint32_t constexpr   PollTaskPeriod_ms() {return 1000;};  // one second

  private:

    MCT8329a_BldcDriver    *_coolerDriver       {nullptr};
    MCT8329a_BldcDriver    *_coolerDriverTwo    {nullptr};
   //  MCT8329a_BldcDriver::PinList _coolerBlowerPins;
   // 
   //  
   //  void _configurePins();

    bool            _inverted       {false};

    float const     MinPwm          {};  // slowest motor goes when powered
    float           _pwm            {0.0};
    float           _target         {0.0};

    HwPwm           *_hwPwm         {nullptr};
    HwPwm           *_hwPwmAlt      {nullptr};

    HighVoltage     *_highVoltage   {nullptr};
    Opto            *_powerDisabled {nullptr};

    void updateMotor( float const );

    float const     Expr_m          {14.0};
    float const     Expr_b          {500.0};
    int const       MinPercent      {75};

    // Takes up to 10 seconds for the blower to match a new setpoint
    // assumes poll Period is 1s
    int const       deltaDuration_s {12};  


    uint32_t        _stateTick      {0};
    static constexpr float computeMinPwm() {return float(Config::pyraHW()? 0.0 :150.0);};

    float constexpr expectedRPM( float const pwm )
    {
      return pwm * Expr_m + Expr_b;
    }

    int constexpr minAcceptableMotorRPM( float const pwmIn )
    {
      return (int( expectedRPM( pwmIn ) ) * MinPercent) / 100;
    }

    void runAST();
};

