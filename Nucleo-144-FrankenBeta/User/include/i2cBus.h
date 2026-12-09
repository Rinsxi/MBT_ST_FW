// ---------------------------------------------------------------------------
// i2cBus.h
//    
// Created: 12/11/2019
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include "stm32f4xx_hal.h"
#include <atomic>

#include "log.h"
#include "subsystem.h"
#include "stm32f4xx_hal.h"
#include "delayTimer.h"

//  Usage:
//  1. Set up the I2C bus channel (1,2, or 3) and bind it to the GPIO
//  pins used via an instantiation of I2CBus() directly with the full
//  I/O version of the constructor
//
//
//  An example for using I2C2, assuming pins are defined in
//  hardwareDefines.h:
//
//  Create a hal_i2c_mspInit() function in stm32F4xx_hal_msp.c per the 
//  instructions in stm32f4xx_hal_i2c.c
//
//  // Declare and initialize the handle
//  // This also requires adding the handle to include/halHandles.h
//  hi2c2 = new I2C_HandleTypeDef
//  hi2c2.Instance = I2C2;
//
//  // Put the handle in the handles structure (for HAL)
//  g_halHandles->i2c2BusHandle = &hi2c2;
//
//  Instantiate I2CBus for I2C2 (suggest matching unit to I2C channel)
//  (Declare _i2c2 in header)
//  _i2c2 = new I2CBus(
//    &hi2c2                  //  handle from above
//    I2C3_SCL_PORT(),
//    I2C3_SCL_PIN(),
//    I2C3_SDA_PORT(),
//    I2C3_SDA_PIN(),
//    400000 );                   //  400kHz bus clock (100kHz default)
//
//  2. For each I2C device on the bus, create a device driver that upcasts
//  the i2c object for the bus by passing a pointer to the object for
//  the bus.
//  e.g. Driver::Driver( 
//    _i2c2, 
//    <device specific parameters, including the right justified 7-bit I2C address>
//  );
//  Do NOT make the driver a derivative of the of the I2CBus class
//

class I2CBus : public Subsystem {
  public:

    // Constructor for SDA and SCL on different ports
    I2CBus(
        char * const              name,
        I2C_HandleTypeDef * const handle,
        GPIO_TypeDef * const      sclPort,
        uint32_t const            sclPin,
        GPIO_TypeDef * const      sdaPort,
        uint32_t const            sdaPin,
        uint32_t const            speed = 100000 );

    // Constructor for SDA and SCL on same port
    I2CBus(
        char * const              name,
        I2C_HandleTypeDef * const handle,
        GPIO_TypeDef * const      port,
        uint32_t const            sclPin,
        uint32_t const            sdaPin,
        uint32_t const            speed = 100000 );

    // Constructor for null bus, allows device driver
    // to be instantiated safely when bus not present
    I2CBus();

    ~I2CBus();

    // Read one byte
    int read(
        uint16_t const devAddr,
        uint8_t *value
        );

    // Set byte register address then read one byte
    int read(
        uint16_t const devAddr,
        uint8_t const reg,
        uint8_t *value
        );

    // Set byte register address then read multiple bytes
    int read(
        uint16_t const devAddr,
        uint8_t const reg,
        uint8_t *arrray, 
        int const len);

    // Set one byte register address and one byte parameter,
    // then read multiple bytes
    int read(
        uint16_t const devAddr,
        uint8_t const reg,
        uint8_t const data,
        uint8_t *valueP,
        int const len);

    //read multiple bytes with no registers
    int read(
        uint16_t const devAddr,
        uint8_t *valueP,
        int const len);

    // write one byte
    int write(uint16_t const devAddr,
        uint8_t const value
        );

    // Set byte register address then write one byte
    int write(
        uint16_t const devAddr,
        uint8_t const reg,
        uint8_t const value
        );

    // Write multiple bytes
    int write(
        uint16_t const devAddr,
        uint8_t* array,
        int const len
        );

    // Write byte register followed by multiple bytes (convenience)
    int write(
        uint16_t const devAddr, 
        uint8_t const reg, 
        uint8_t* array, 
        int const len
        ) {

      int const MaxNumBytes {8};
      if( len > MaxNumBytes ){
        return Subsystem::SS_FAIL;
      }

      uint8_t buf[MaxNumBytes + 1] {reg};

      memcpy( buf+1, array, len );
      return write( devAddr, buf, len + 1 );
    }


    // If we instantiate the bus to probe it, but don't find anything,
    // then we can use this to remove it while leaving the object.
    void notPreset(){ ssPresent(false); };

    // A reset can leave a slave mid-byte, holding SDA low. Clock SCL until
    // SDA rises (nine clocks maximum), then generate a stop. No-op when
    // both lines are already high.
    void releaseBus();
  private:

    I2C_HandleTypeDef *_handle;
    GPIO_TypeDef      *_sclPort;
    uint32_t          _sclPin;
    GPIO_TypeDef*     _sdaPort;
    uint32_t          _sdaPin;
    std::atomic_flag  _busy;


    void logError(char *tag, int error);

    const int   _i2cTimeout = 100;

    int coreRead(uint16_t const devAddr, uint8_t *reg, int const regLen, uint8_t *valueP, int const readLen);
    bool waitForGPIOstateTimeout(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state, uint32_t timeout);
    void I2C_ClearBusyFlagErratum(I2C_HandleTypeDef* handle, uint32_t timeout);

    DelayTimer  _i2cDelayTimer;
    bool        _flagIsBusy   {false};
};


// eof
