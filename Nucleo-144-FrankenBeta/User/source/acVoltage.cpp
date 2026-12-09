// ---------------------------------------------------------------------------
// acVoltage.cpp
//
// Determination of AC input voltage
//
// Created: 4/25/2024
// ---------------------------------------------------------------------------
//
#include "acVoltage.h"
#include "nvStore.h"

AcVoltage::AcVoltage(
    AnalogChannel *sensor,
    TempSensor *htrSensor
    )
  :
  _iSense(sensor),
  _htrSensor(htrSensor)
{
  resetMeasurementState();
};

//
// Vin management
//
int
AcVoltage::vIn()
{
  int32_t nvVin {0};
  g_nvStore->read( NvStore::IntInputVoltage, nvVin );
  if( 0 == nvVin )
  {
    // use the Constants temperature since not stored in NvStore
    return Constants::ACinputPowerVolts( Config::id() );
  }
  else
  {
    // reduntantly bound the number, just in case the value was trashed
    return int(Units::bound( float(nvVin + 0.5 ), VrmsMin, VrmsMax ));
  }
}

void
AcVoltage::setVin( int const v )
{

  int32_t vIn = v;

  if( 0 != vIn )
  {
    vIn = int32_t( Units::bound( float(vIn), VrmsMin, VrmsMax ) );
  }
  g_nvStore->write( NvStore::IntInputVoltage, vIn, true );
  g_sysMon->printf( MsgType::INFO, "Input Voltage set to %dVAC\r", this->vIn() );
  _newVinFlag = true; // flag that we've updated vIn so airController maxPwm gets updated
}

void AcVoltage::startMeasurement(bool lowDuty)
{
  if( State::Idle == _state )
  {
    resetMeasurementState();
    _state    = MeasurementInit;

    /* only re-arm the Vrms measurement if it was requested for the next cycle */
    if(_checkVrmsEligibilityNextCycle)
    {
      _checkVrmsEligibilityNextCycle = false;
      _checkVrmsEligibility = true;
      _doVrmsMeasurement = false;
    }
  }

  /* update duty cycle flag, if duty cycle is too low our measurement may be invalid */
  _lowDuty = lowDuty;
}

//
// AcVoltage current measurement and voltage computation
void
AcVoltage::pollTask()
{
  AcVoltage::State nextState = _state;

  int   adcValue {0};
  float heaterTemp {0.0f};

  switch(_state)
  {
    case Idle:
    default:
      break;

    case MeasurementInit:

      {
        if( _checkVrmsEligibility )
        {
          _checkVrmsEligibility = false;
          TempSensor::Error err = TempSensor::ERROR;

          if(_htrSensor != nullptr)
          {
             err = _htrSensor->getFValue(heaterTemp);
          }

          if(
              err == TempSensor::SUCCESS
              && Units::degCtoF(heaterTemp) <= 110
            )
          {
            g_sysMon->printf( "AcVoltage: Heater at %dF, starting measurement\r", Units::degCtoF( heaterTemp ) );
            /*
                Enable Vrms measurement only when the heater is not too hot.
                If the heater is too hot, or temperature cannot be read, this code
                skips the Vrms measurement and leaves the existing configured/stored
                input voltage in effect.
            */
            _doVrmsMeasurement = true; 
          }
          else if(  err == TempSensor::SUCCESS 
                    && Units::degCtoF(heaterTemp) > 110 )
          {
            g_sysMon->printf( "AcVoltage: Heater at %dF is too hot to compute voltage\r", Units::degCtoF( heaterTemp ) );
          }
          else
          {
            g_sysMon->printf( "AcVoltage: Failed to get heater temperature, cannot compute voltage\r" );
          }
        }

        nextState = MeasurementStart;
      }
      break;

    case MeasurementStart:
      _peakPos  = _peakNeg = ADC_f_V(3.3 / 2.0);
      _tick     = 0;

      nextState = MeasurementInProgress;
      break;

    case MeasurementInProgress:

      if( _iSense->read(adcValue) == HAL_OK )
      {
        if( adcValue > _peakPos )
        {
          _peakPos = adcValue;
        }
        else if (adcValue < _peakNeg )
        {
          _peakNeg = adcValue;
        }
      }

      _tick++;
      if( _tick > TickDurationTicks )
      {
        nextState = MeasurementReport;
      }
      break;

    case MeasurementReport:

      {
        if( _lowDuty )
        {
          _liveIrms  = 0.0f;
        }
        else
        {
          _liveIrms  = Irms_f_p2pValue(_peakPos - _peakNeg);
        }
        

        if( _doVrmsMeasurement )
        {
          _doVrmsMeasurement = false;


          //!TODO: uncomment when ready to do dynamic Vrms calculation
          // float Vrms = Vrms_f_Irms(_liveIrms);

          /*  hardcode Vrms */
          float Vrms = 120.0f;

          if( Vrms > ( VrmsMin - 5 ) && Vrms < ( VrmsMax + 2 ) )
          {
            // If not in bounds within limits, don't change our setting
            _computedVrms = Units::bound( Vrms, VrmsMin, VrmsMax );
            setVin( int( _computedVrms ));
          }

          g_sysMon->printf( "\rAcVoltage: Irms = %5.1fA, Vrms = %5.1fV, inputVoltageVrms = %5.0fV\r",
              _liveIrms,
              Vrms,
              _computedVrms
              );
        }
      };

      nextState = Idle;
      break;

  }

  _state = nextState;
}

void AcVoltage::performVrmsMeasurement()
{
  _checkVrmsEligibilityNextCycle = true;
}

void AcVoltage::resetMeasurementState()
{
  _state            = Idle;
  _computedVrms     = VrmsMax;
  _newVinFlag       = false;
  _checkVrmsEligibility = false;
  _doVrmsMeasurement = false;
}