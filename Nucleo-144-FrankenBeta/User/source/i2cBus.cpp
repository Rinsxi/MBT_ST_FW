// ---------------------------------------------------------------------------
// i2cBus.cpp
//
// Created: 11/20/2019  Copenhagen
//
// ---------------------------------------------------------------------------

#include <stdio.h>
#include <string.h>
#include "stm32f4xx_hal.h"

#include "constants.h"
#include "hardwareDefines.h"

#include "systemMonitor.h"
#include "delayTimer.h"

#include "i2cBus.h"

//-----------------
// Instantiation
//-----------------
I2CBus::I2CBus(
    char * const              name,
    I2C_HandleTypeDef * const handle,
    GPIO_TypeDef * const      sclPort,
    uint32_t const            sclPin,
    GPIO_TypeDef * const      sdaPort,
    uint32_t const            sdaPin,
    uint32_t const            speed
    ) :
    Subsystem::Subsystem(name),
    _handle(handle),
    _sclPort(sclPort),
    _sclPin(sclPin),
    _sdaPort(sdaPort),
    _sdaPin(sdaPin),
    _busy(ATOMIC_FLAG_INIT)
{

  if( nullptr != handle ){
    this->ssPresent(true);

    // Clocks and Pins are set up by mspInit() by HAL_I2C_Init
    HAL_I2C_DeInit(handle);
    // Set up the I2C module
    handle->Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    handle->Init.ClockSpeed      = speed;
    handle->Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    // handle->Init.DutyCycle       = I2C_DUTYCYCLE_16_9;
    handle->Init.DutyCycle       = I2C_DUTYCYCLE_2;
    handle->Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    handle->Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;  
    handle->Init.OwnAddress1     = 0;
    handle->Init.OwnAddress2     = 0;
    // Need error handling here!
    if( HAL_OK == HAL_I2C_Init(handle) ){
      this->ssEnable(true);
    }
  }
};

I2CBus::I2CBus(
    char * const              name,
    I2C_HandleTypeDef * const handle,
    GPIO_TypeDef * const      port,
    uint32_t const            sclPin,
    uint32_t const            sdaPin,
    uint32_t const            speed
  ) :
  I2CBus::I2CBus( name, handle, port, sclPin, port, sdaPin, speed )
{};

I2CBus::I2CBus() :
  I2CBus::I2CBus( "I2C None", nullptr, nullptr, 0, nullptr, 0, 0 )
{};

I2CBus::~I2CBus(){};

//-----------------------------
// overloaded read function(s)
//        - if register present, it gets written before the one or more byte read.
//          else (no reg param), single byte read
//-----------------------------
int I2CBus::read(uint16_t const devAddr,  uint8_t const reg, uint8_t *valueP)
{
  uint8_t regCopy {reg};
  return coreRead( devAddr, &regCopy, 1, valueP, 1 );
}

int I2CBus::read(uint16_t const devAddr,  uint8_t const reg, uint8_t *valueP, int const len)
{
  uint8_t regCopy {reg};
  return coreRead( devAddr, &regCopy, 1, valueP, len );
}

int I2CBus::read(uint16_t const devAddr, uint8_t const reg, uint8_t const data, uint8_t *valueP, int const len){
  uint8_t wrBuf[2] {reg, data};
  return coreRead( devAddr, wrBuf, 2, valueP, len );
}

int I2CBus::coreRead(uint16_t const devAddr,  uint8_t *reg, int const regLen, uint8_t *valueP, int const dataLen)
{
  if( not this->ssEnable() ){
    return Subsystem::SS_NOT_AVAIL;
  }

  int errorCode = Subsystem::SS_FAIL;
  int rval;

  if( regLen > 0 ){
    _i2cDelayTimer.mark();
    while(_flagIsBusy = _busy.test_and_set() )
    {
      if( _i2cDelayTimer.checkAfter_ms(100) )
      {
        break;
      }
    }
    if( _flagIsBusy )
    {
        logError("Atomic Busy Flag Timeout", HAL_ERROR);
        return Subsystem::SS_FAIL;
    }
    else
    {
      rval = write(devAddr, reg, regLen);
      if (rval != HAL_OK)
      {
        _busy.clear();
        logError("I2C Read/Write Reg", rval);
        return Subsystem::SS_FAIL;
      }
    }
  }
  for( int i = 0; i < 2 && Subsystem::SS_OK != errorCode; i++ ){
    rval = HAL_I2C_Master_Receive(_handle, devAddr, valueP, dataLen, _i2cTimeout);

    if (rval == HAL_OK)
    {
      errorCode = Subsystem::SS_OK;
    }
    else
    {
      if(rval == HAL_BUSY && 0 == i){
        I2C_ClearBusyFlagErratum(_handle, _i2cTimeout);
      }
      errorCode = HAL_OK == rval ? Subsystem::SS_OK : Subsystem::SS_FAIL;
    }
  }
  if( regLen > 0 ){
    _busy.clear();
  }

  return errorCode;
}


int I2CBus::read(uint16_t const devAddr, uint8_t *valueP)
{
  return coreRead( devAddr, nullptr, 0, valueP, 1);
}

int I2CBus::read(uint16_t const devAddr, uint8_t *valueP, int const len)
{
  return coreRead( devAddr, nullptr, 0, valueP,len);
}

//-----------------------------
// overloaded write function(s)
//-----------------------------

int I2CBus::write(uint16_t const devAddr,  uint8_t const reg, uint8_t const value)
{
  uint8_t wBuff[2];

  wBuff[0] = reg;
  wBuff[1] = value;

  return write(devAddr, wBuff, 2);
}


int I2CBus::write(uint16_t const devAddr, uint8_t const value)
{
  uint8_t valueCopy {value};
  return write(devAddr, &valueCopy, 1);
}

int I2CBus::write(uint16_t const devAddr, uint8_t * buffer, int const len)
{
  if( not this->ssEnable() ){
    return Subsystem::SS_NOT_AVAIL;
  }

  int errorCode = Subsystem::SS_FAIL;
  int rval;

  for( int i = 0; i < 2 && Subsystem::SS_OK != errorCode; i++ ){
    rval = HAL_I2C_Master_Transmit(_handle, devAddr, buffer, len, _i2cTimeout);

    if (rval == HAL_OK)
    {
      errorCode = Subsystem::SS_OK;
    }
    else
    {
      if(rval == HAL_BUSY && 0 == i){
        I2C_ClearBusyFlagErratum(_handle, _i2cTimeout);
      }
      errorCode = HAL_OK == rval ? Subsystem::SS_OK : Subsystem::SS_FAIL;
    }
  }

  return errorCode;
}


void I2CBus::logError(char * withStr, int numb)
{

  if (Constants::i2cDebugVerbose(Config::id())) 
  {
    switch (numb)
    {
      case 0:
        break;
      case -1: 
        g_sysMon->printf( "YIKES: %s failed with not present\r", withStr);
        break;
      case -2:
        g_sysMon->printf( "YIKES: %s failed with not implemented\r", withStr);
        break;
      default: 
        g_sysMon->printf( "YIKES: %s failed with %d\r", withStr ,numb);
        break;
    }
  }
}

bool
I2CBus::waitForGPIOstateTimeout(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state, uint32_t timeout)
{
    uint32_t Tickstart = HAL_GetTick();
    bool ret = true;
    /* Wait until flag is set */
    for(;(state != HAL_GPIO_ReadPin(port, pin)) && (true == ret);)
    {
        /* Check for the timeout */
        if (timeout != HAL_MAX_DELAY)
        {
            if ((0U == timeout ) || ((HAL_GetTick() - Tickstart) > timeout))
            {
                ret = false;
            }
            else
            {
            }
        }
        asm("nop");
    }
    return ret;
}


void
I2CBus::I2C_ClearBusyFlagErratum(I2C_HandleTypeDef* handle, uint32_t timeout)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    // 1. Clear PE bit.
    CLEAR_BIT(handle->Instance->CR1, I2C_CR1_PE);

    //  2. Configure the SCL and SDA I/Os as General Purpose Output Open-Drain, High level (Write 1 to GPIOx_ODR).
    HAL_I2C_DeInit(handle);

    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStructure.Pull = GPIO_NOPULL;

    GPIO_InitStructure.Pin = _sclPin;
    HAL_GPIO_Init(_sclPort, &GPIO_InitStructure);

    GPIO_InitStructure.Pin = _sdaPin;
    HAL_GPIO_Init(_sdaPort, &GPIO_InitStructure);

    // 3. Check SCL and SDA High level in GPIOx_IDR.
    HAL_GPIO_WritePin(_sdaPort, _sdaPin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(_sclPort, _sclPin, GPIO_PIN_SET);

    waitForGPIOstateTimeout(_sclPort, _sclPin, GPIO_PIN_SET, timeout);
    waitForGPIOstateTimeout(_sdaPort, _sdaPin, GPIO_PIN_SET, timeout);

    // 4. Configure the SDA I/O as General Purpose Output Open-Drain, Low level (Write 0 to GPIOx_ODR).
    HAL_GPIO_WritePin(_sdaPort, _sdaPin, GPIO_PIN_RESET);

    // 5. Check SDA Low level in GPIOx_IDR.
    waitForGPIOstateTimeout(_sdaPort, _sdaPin, GPIO_PIN_RESET, timeout);

    // 6. Configure the SCL I/O as General Purpose Output Open-Drain, Low level (Write 0 to GPIOx_ODR).
    HAL_GPIO_WritePin(_sclPort, _sclPin, GPIO_PIN_RESET);

    // 7. Check SCL Low level in GPIOx_IDR.
    waitForGPIOstateTimeout(_sclPort, _sclPin, GPIO_PIN_RESET, timeout);

    // 8. Configure the SCL I/O as General Purpose Output Open-Drain, High level (Write 1 to GPIOx_ODR).
    HAL_GPIO_WritePin(_sclPort, _sclPin, GPIO_PIN_SET);

    // 9. Check SCL High level in GPIOx_IDR.
    waitForGPIOstateTimeout(_sclPort, _sclPin, GPIO_PIN_SET, timeout);

    // 10. Configure the SDA I/O as General Purpose Output Open-Drain , High level (Write 1 to GPIOx_ODR).
    HAL_GPIO_WritePin(_sdaPort, _sdaPin, GPIO_PIN_SET);

    // 11. Check SDA High level in GPIOx_IDR.
    waitForGPIOstateTimeout(_sdaPort, _sdaPin, GPIO_PIN_SET, timeout);

    // 12. Configure the SCL and SDA I/Os as Alternate function Open-Drain.
    //      Don't really want to know about alternate, HAL_I2C_MspInit() cand do the job
      HAL_I2C_MspInit(handle);

    // 13. Set SWRST bit in I2Cx_CR1 register.
    SET_BIT(handle->Instance->CR1, I2C_CR1_SWRST);
    asm("nop");

    /* 14. Clear SWRST bit in I2Cx_CR1 register. */
    CLEAR_BIT(handle->Instance->CR1, I2C_CR1_SWRST);
    asm("nop");

    /* 15. Enable the I2C peripheral by setting the PE bit in I2Cx_CR1 register */
    SET_BIT(handle->Instance->CR1, I2C_CR1_PE);
    asm("nop");

    // Call initialization function.
    HAL_I2C_Init(handle);
}

void
I2CBus::releaseBus()
{
  if( not this->ssEnable()
      || nullptr == _handle
      || nullptr == _handle->Instance
      || nullptr == _sclPort
      || nullptr == _sdaPort )
  {
    return;
  }

  uint16_t const sclPin = static_cast<uint16_t>(_sclPin);
  uint16_t const sdaPin = static_cast<uint16_t>(_sdaPin);

  if( GPIO_PIN_SET == HAL_GPIO_ReadPin(_sclPort, sclPin)
      && GPIO_PIN_SET == HAL_GPIO_ReadPin(_sdaPort, sdaPin) )
  {
    return;
  }

  GPIO_InitTypeDef gpio = {0};
  int const maxClocks = 9;
  int clocks = 0;
  uint32_t const edgeWait_ms = 10;
  uint32_t const halfBit_us = 20;

  CLEAR_BIT(_handle->Instance->CR1, I2C_CR1_PE);
  HAL_I2C_DeInit(_handle);

  gpio.Mode = GPIO_MODE_OUTPUT_OD;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;

  gpio.Pin = _sclPin;
  HAL_GPIO_Init(_sclPort, &gpio);
  gpio.Pin = _sdaPin;
  HAL_GPIO_Init(_sdaPort, &gpio);

  // Release both lines. SDA stays an input from the slave's point of view
  // so it can finish the byte it was sending.
  HAL_GPIO_WritePin(_sdaPort, sdaPin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(_sclPort, sclPin, GPIO_PIN_SET);
  DelayTimer::delay_us(halfBit_us);

  for( ; clocks < maxClocks && GPIO_PIN_RESET == HAL_GPIO_ReadPin(_sdaPort, sdaPin); clocks++ )
  {
    HAL_GPIO_WritePin(_sclPort, sclPin, GPIO_PIN_RESET);
    DelayTimer::delay_us(halfBit_us);
    HAL_GPIO_WritePin(_sclPort, sclPin, GPIO_PIN_SET);
    waitForGPIOstateTimeout(_sclPort, sclPin, GPIO_PIN_SET, edgeWait_ms);
    DelayTimer::delay_us(halfBit_us);
  }

  // Stop: SDA rises while SCL is high.
  HAL_GPIO_WritePin(_sdaPort, sdaPin, GPIO_PIN_RESET);
  DelayTimer::delay_us(halfBit_us);
  HAL_GPIO_WritePin(_sclPort, sclPin, GPIO_PIN_SET);
  waitForGPIOstateTimeout(_sclPort, sclPin, GPIO_PIN_SET, edgeWait_ms);
  DelayTimer::delay_us(halfBit_us);
  HAL_GPIO_WritePin(_sdaPort, sdaPin, GPIO_PIN_SET);
  DelayTimer::delay_us(halfBit_us);

  HAL_I2C_Init(_handle);

  if( nullptr != g_sysMon )
  {
    g_sysMon->printf( "%s released SDA after %d clocks\r", this->ssName(), clocks );
  }
}

//eof
