// ---------------------------------------------------------------------------
// analogChannel.h
//
// Analog input channel, header
//
// Created: 4/24/2024
// ---------------------------------------------------------------------------

#include "analogChannel.h"

#include "errorHandler.h"
extern ErrorHandler* g_errorHandler;

AnalogChannel::AnalogChannel (
    char*         name,
    ADC_TypeDef*  adc,
    uint32_t      prescaler,
    uint32_t      resolution,
    uint32_t      channel,
    uint32_t      samplingTime,
    GPIO          gpio
) :
  _name(name),
  _channel(channel),
  _samplingTime(samplingTime),
  _gpio(gpio)
{

  _adcHandle.Instance                   = adc;
  _adcHandle.Init.ClockPrescaler        = prescaler;
  _adcHandle.Init.Resolution            = resolution;
  _adcHandle.Init.ScanConvMode          = DISABLE;     /* Sequencer disabled (ADC conversion on only 1 channel: channel set on rank 1) */
  _adcHandle.Init.ContinuousConvMode    = DISABLE;     /* Continuous mode disabled to have only 1 conversion at each conversion trig */
  _adcHandle.Init.DiscontinuousConvMode = DISABLE;     /* Parameter discarded because sequencer is disabled */
  _adcHandle.Init.NbrOfDiscConversion   = 0;
  _adcHandle.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;        /* Conversion start trigged at each external event */
  _adcHandle.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
  _adcHandle.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
  _adcHandle.Init.NbrOfConversion       = 1;
  _adcHandle.Init.DMAContinuousRequests = DISABLE;
  _adcHandle.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;

  g_sysMon->printf( "%s: Initializing\r", _name );

  HAL_StatusTypeDef halStatus = HAL_ADC_Init(&_adcHandle);
  if( halStatus != HAL_OK )
  {
    /* ADC initialization Error */
    g_sysMon->printf( "%s: HAL_ADC_INIT() returned %d\r", _name, halStatus );
    //g_errorHandler->registerError(ErrorHandler::HAL_ERROR_STARTING_ADC, __FILE__, __LINE__);
  }

  ADC_ChannelConfTypeDef sConfig {0};

  sConfig.Channel      = channel;
  sConfig.Rank         = 1;
  sConfig.SamplingTime = samplingTime;
  sConfig.Offset       = 0;

  halStatus = HAL_ADC_ConfigChannel(&_adcHandle, &sConfig);
  if( halStatus != HAL_OK )
  {
    /* Channel Configuration Error */
    g_sysMon->printf( "%s: HAL_ADC_ConfigChannel() returned %d\r", _name, halStatus );
    //g_errorHandler->registerError(ErrorHandler::HAL_ERROR_STARTING_ADC, __FILE__, __LINE__);
  }
}

HAL_StatusTypeDef
AnalogChannel::readImmediate( int &adcValue)
{
    HAL_StatusTypeDef halStatus = HAL_OK;

    halStatus = this->start();
    if( HAL_OK != halStatus )
    {
      g_sysMon->printf( "%s: HAL_ADC_Start() returned %d\r", _name, halStatus );
    }
    return this->read( adcValue );
}

HAL_StatusTypeDef
AnalogChannel::read( int &adcValue)
{
  HAL_StatusTypeDef halStatus = HAL_OK;

  // By having a timeout of 1ms we can do a read right after a start,
  // but not lose any time if the conversion is previously completed
  
  if( (halStatus = HAL_ADC_PollForConversion( &_adcHandle, this->PollWait_us )) == HAL_OK)
  {
    adcValue = HAL_ADC_GetValue(&_adcHandle);
    halStatus = HAL_ADC_Stop(&_adcHandle);
    if( HAL_OK != halStatus )
    {
      g_sysMon->printf( "%s: HAL_ADC_Stop() returned %d\r", _name, halStatus );
    }
    halStatus = this->start();
    if( HAL_OK != halStatus )
    {
      g_sysMon->printf( "%s: HAL_ADC_Start() returned %d\r", _name, halStatus );
    }
//    HAL_ADC_Stop(&_adcHandle);
  }
  else
  {
    g_sysMon->printf( "%s: HAL_ADC_PollForConversion() returned %d\r", _name, halStatus );
  }

  return halStatus;
}

