// ---------------------------------------------------------------------------
// acVoltage.h
//
// Determination of AC input voltage, header
//
// Created: 4/25/2024
// ---------------------------------------------------------------------------
//

#pragma once

#include <cmath>

#include "config.h"
#include "units.h"

#include "analogChannel.h"
#include "tempSensor.h"

class AcVoltage
{
  public:

    enum State
    {
      Idle,
      MeasurementInit,
      MeasurementStart,
      MeasurementInProgress,
      MeasurementReport,
      MeasurementComplete,
    };

    enum GetStatus
    {
      Okay        = 0,
      NotReady,
    };

    // Voltage Input management

    int vIn();

    void setVin( int const v);

    // Current measurement to support voltage determination

    // getters

    State state(){ return _state; };

    float constexpr acInputCurrent() { return _liveIrms; };

    // setters

    void resetMeasurementState();

    void startMeasurement(bool lowDuty);
    
    bool vInNewMeasurement()
    {
      bool flag = _newVinFlag;
      _newVinFlag = false;
      return flag;
    }

    float getVoltage(unsigned int adcValue)
    {
      return V_f_ADC(adcValue); // Convert ADC value to voltage
    }

    float getIrmsMax() { return IrmsMax; }
    float getIrmsMin() { return IrmsMin; }

    AcVoltage(
        AnalogChannel*,
        TempSensor*
        );  // iSense analog input
    virtual ~AcVoltage() = default;

    void pollTask();
    /*
      allow Vrms measurement eligibility to be checked and then perform the measurement if eligible.
    */
    void performVrmsMeasurement();
    static int const PollPeriod_us      {300};

  private:

    AnalogChannel     *_iSense          {nullptr};

    // Note, unless otherwise specified:
    //  Voltage in Volts
    //  Current in Amperes
    //  Resistance in Ohms
    //  Power in Watts
    //  ADC unsigned int, range 0..( (1 << (# bits)) - 1)

    // constants
    float const       VrmsMin = int( Constants::minACvoltageIn(Config::id()) );
    float const       VrmsMax = int( Constants::maxACvoltageIn(Config::id()) );
    float const       Heater_W          {4.0 * 1000.0 };
    float const       RheaterOhm        { 5.6F };
    float const       IrmsMax = VrmsMax / RheaterOhm;
    float const       IrmsMin = VrmsMin / RheaterOhm;
    // float const       RheaterOhm        { (VrmsMin * VrmsMin) / (Heater_W ) };
    float const       VrmsDefault       {240.0F}; // gives lowest duty cycle

    // sensor / ADC constants
    float const       ACS71240_mVperA   {44.0F}; // From data sheet
    float const       VDDa              {3.3F};  // STM32F Analog VDD (possible to measure on STM32)
    int const         ADC_max           { (1 << 12) - 1 };  // 12 bit ADC
    float constexpr   sensor_mV( int const count );

    // convenience functions

    float V_f_ADC( unsigned int const adcValue )
    {
      return (float(adcValue) * VDDa) / float(ADC_max);
    };
    int ADC_f_V( float const v )
    {
      return int((v / VDDa) * float( ADC_max ));
    };

    float constexpr   Ipp_f_Vpp( float const Vpp ) { return Vpp * 1000.0 / ACS71240_mVperA; };
      float constexpr   Vpp_f_Ipp( float const Ipp ) { return Ipp * ACS71240_mVperA / 1000.0; };

    float constexpr   Irms_f_Ipp( float const Ipp ) { return (Ipp * 0.5F) / sqrt(2.0F); };
      float constexpr   Ipp_f_Irms( float const Irms ) { return Irms * sqrt(2.0) * 2.0; };

    float constexpr   Vrms_f_Irms( float const Irms ){ return Irms * RheaterOhm; };

    float constexpr Vrms_f_p2pValue( int const deltaValue )
    {
      float Irms   = Irms_f_p2pValue( deltaValue );
      return Vrms_f_Irms( Irms );
    };

    float constexpr Irms_f_p2pValue( int const deltaValue )
    {
      float Vpp         = V_f_ADC( deltaValue );
      float Ipp         = Ipp_f_Vpp( Vpp );
      return Irms_f_Ipp( Ipp );
    };


    // state variables
    State             _state            {Idle};
    int               _peakPos, _peakNeg;
    float             _liveIrms         {0.0};
    float             _computedVrms {VrmsMax};
    int               _tick             {0};
    /* Setting Tick Period Duration for 1 second */
    int const         TickDurationTicks {1 /* sec */ * 1000000 /* us/sec */ / PollPeriod_us};

    TempSensor        *_htrSensor       {nullptr};

    bool              _newVinFlag       {false};

    /* _checkVrmsEligibilityNextCycle ensures that measurement eligibility is checked on the next poll cycle */
    bool              _checkVrmsEligibilityNextCycle{false};
    bool              _checkVrmsEligibility{false};
    bool              _doVrmsMeasurement {false};
    bool             _lowDuty           {false};
};

