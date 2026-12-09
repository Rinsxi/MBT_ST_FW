// ---------------------------------------------------------------------------
// spi.h
//    
// Description: Manages a spi interface.  Currently does only reads, and only
//   of 2 bytes. They are done asynchronously using the SPI's 'read complete'
//   interrupt.
//
// Created: 12/7/2015
// ---------------------------------------------------------------------------

#pragma once

#include "stm32f4xx_hal.h"
#include "digitalOutput.h"

class Spi {
public:
  enum Status {
    SUCCESS,
    FAIL
  };

  Spi();
  ~Spi() {};

  Status initiateRead();

  // these get called in interrupt context when a read has completed or
  //   has failed with an error
  void readCompleted_ISR();
  void readErrorOccurred_ISR(uint32_t halErrorCode);

private:
  void setMux();
  void setCS();
  void resetCS();

  // constants
  static const int _kReadBufferSize = 4;

  // HAL handle
  SPI_HandleTypeDef* _halHandle;

  // chip select GPIO
  DigitalOutput* _chipSelect1;
  DigitalOutput* _chipSelect2;
  DigitalOutput* _chipSelect3;
  DigitalOutput* _chipSelect4;
  DigitalOutput* _chipSelect5;
  DigitalOutput* _muxAD0;
  DigitalOutput* _muxAD1;
  DigitalOutput* _muxAD2;
  DigitalOutput* _muxENA;

  // read buffer
  uint8_t _readBuffer[_kReadBufferSize];

  // state
  Status   _statusOfLastRead;
  uint8_t  _address;
  uint8_t  _gemini;
};
