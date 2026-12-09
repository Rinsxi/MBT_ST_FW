// ---------------------------------------------------------------------------
// analogChannel.h
//
// Analog input channel, header
//
// Created: 4/24/2024
// ---------------------------------------------------------------------------

#pragma once

#include "stm32f4xx_hal.h"
#include "stmGpio.h"
#include "systemMonitor.h"

enum class AnalogChannels
{
  Isense,
  coolingFanCurrent,
  Num,
};

//
//  /**
//    * @brief  HAL Status structures definition
//    */
//  typedef enum
//  {
//    HAL_OK       = 0x00U,
//    HAL_ERROR    = 0x01U,
//    HAL_BUSY     = 0x02U,
//    HAL_TIMEOUT  = 0x03U
//  } HAL_StatusTypeDef;
//


class AnalogChannel
{
  public:

    char const *name() { return _name; };
    HAL_StatusTypeDef  inline start()
    {
      return HAL_ADC_Start(&_adcHandle);
    };

    // read last conversion and start a new one for next read
    HAL_StatusTypeDef read( int &adcValue);

    // start a conversion and poll for results
    HAL_StatusTypeDef readImmediate( int &adcValue);

    AnalogChannel(
        char*         name,
        ADC_TypeDef*  adc,
        uint32_t      prescaler,
        uint32_t      resolution,
        uint32_t      channel,
        uint32_t      samplingTime,
        GPIO          gpio
      );
    virtual ~AnalogChannel() = default;

  private:

    ADC_HandleTypeDef   _adcHandle  {0};

    char                *_name;
    uint32_t            _channel;
    uint32_t            _samplingTime;

    GPIO                _gpio;

    int const           PollWait_us {5};

};
