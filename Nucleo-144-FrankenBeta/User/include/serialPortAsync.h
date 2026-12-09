// ---------------------------------------------------------------------------
// serialPortAsync.h
//    
// Description: The SerialPort class performs non-blocking reads (via
//   interrupts from the UART peripheral), but it blocks on writes.  The
//   SerialPortAsync class performs non-blocking writes via an interrupt
//   mechanism.  It is meant to be a drop-in replacement for the SerialPort
//   class should non-blocking write functionality be needed.  It did see 
//   limited use in the early bringup of the board, without any problems.  It is
//   significantly more complex however than the SerialPort class.  It would be
//   wise to retest before dropping it in as a replacement.
//
// Created: 4/23/2020
// ---------------------------------------------------------------------------

#pragma once

#include "stm32f4xx_hal.h"
//#include "serialPort.h"
#include "digitalOutput.h"
#include "delayTimer.h"

//#define LOGIC_ANALYZER_DEBUG

#include "serialPortObserver.h"

class SerialPortAsync {
public:
  enum Name {
    HOST_PORT,
    DEBUG_PORT,
    BLU_PORT,
  };
  SerialPortAsync(Name name, 
      DigitalOutput * dePin = nullptr,
      DigitalOutput * rdPin = nullptr
      );
  ~SerialPortAsync() {};

  // write() should not be called in ISR context
  void write(const char* text, int len, bool blocking=false);
  void writeStr(const char* str, bool blocking=false);  // for null-terminated strings

  void registerObserver(SerialPortObserver *observer);

  void charArrived_ISR();
  void writeTransmitCompleted_ISR();

  // misc
  void getErrorCounts(int& parityErrorCount, int& noiseErrorCount,
                      int& frameErrorCount,  int& readOverrunErrorCount,
                      int& unknownErrorCount);
  void resetErrorCounts();

  void halErrorOccurred_ISR(uint32_t halErrorCode);

  /* Logs the error count, last error code and per-error counts when the
     count has grown since the last call; main loop only. */
  void logNewErrors(char const *portName);

  unsigned int bytesReceived(bool const clear = false){
    int count = _receivedByteCount;
    if(clear) { _receivedByteCount = 0; }
    return count;
  };

  unsigned int errorISRcount(bool const clear = false){
    int count = _errorISRcount;
    if(clear) { _errorISRcount= 0; }
    return count;
  };

  unsigned int SR() {return 0x03ff & _halHandle->Instance->SR; };
  unsigned int CR1(){return 0xffff & _halHandle->Instance->CR1; };
  unsigned int lastUartError(bool const clear = false){
    unsigned int lastError = _lastUartError;
    if( clear ){
      _lastUartError = 0;
    }
    return lastError;
  };
  uint32_t maxProcessingTime(){return _maxProcessingTime; };

private:
  typedef struct{
    int head;
    int tail;
    int size;
    bool full;
    uint8_t * data;
  }TRINGBUFF;
  
  TRINGBUFF _tx;
  
  int pushData(TRINGBUFF *buffer, uint8_t *data, int len);
  int popData(TRINGBUFF *buffer, uint8_t *data, int len);
  int spaceAvailable(TRINGBUFF *buffer);
  
  // constants
  const int _kWriteBufferSize;
  
  // buffers
  uint8_t* _readBuffer;
  uint8_t* _writeBuffer;

  // state
  int _parityErrorCount{0};
  int _noiseErrorCount{0};
  int _frameErrorCount{0};
  int _readOverrunErrorCount{0};
  int _unknownErrorCount{0}; // error callbacks with none of the four flags


  bool _readsEnabled{false};
  unsigned int _loggedErrorCount{0};
  unsigned int  _receivedByteCount;
  unsigned int  _errorISRcount;
  uint32_t      _lastUartError;
  uint32_t      _maxProcessingTime;
  DelayTimer    *_timer;

  // HAL handle
  UART_HandleTypeDef* _halHandle;
  DigitalOutput* _txEnable;
  DigitalOutput* _rxDisable;
#ifdef LOGIC_ANALYZER_DEBUG
  DigitalOutput* _testSync;
#endif

  // observer (for reads)
  SerialPortObserver* _obs;

  // private member functions
  void initiateRead();

};

