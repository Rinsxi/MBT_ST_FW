// ---------------------------------------------------------------------------
// serialPortAsync2.cpp
//    rck
// Created: 04/23/2020
// ---------------------------------------------------------------------------

#include "serialPortAsync.h"
#include <stdio.h>   // for NULL
#include <string.h>  // for memcpy
#include "errorHandler.h"
#include "halHandles.h"
#include "systemMonitor.h"

extern ErrorHandler* g_errorHandler;
extern HalHandles*   g_halHandles;

SerialPortAsync::SerialPortAsync(Name name, DigitalOutput* dePin, DigitalOutput* rdPin)
  : _kWriteBufferSize(1024),
    _errorISRcount(0),
    _lastUartError(0),
    _maxProcessingTime(0),
    _obs(nullptr),
    _txEnable(dePin),
    _rxDisable(rdPin),
    _receivedByteCount(0)
{
  // tx buffer
  _tx.tail = 0;
  _tx.head = 0;
  _tx.full = false;

  _tx.size = _kWriteBufferSize;
  _tx.data = new uint8_t[_tx.size];

  // rx buffer
  _readBuffer =  new uint8_t[1];

  // write buffer
  _writeBuffer = new uint8_t[_kWriteBufferSize];

#ifdef LOGIC_ANALYZER_DEBUG
  _testSync    = new DigitalOutput(DigitalOutput::TEST_SYNC);
  _testSync->off();
#endif

  bool writeOnly = false;

  _timer       = new DelayTimer();
  switch (name) {
    case HOST_PORT:
      _halHandle = g_halHandles->hostUartHandle;
      break;
    case DEBUG_PORT:
      _halHandle = g_halHandles->debugUartHandle;
      writeOnly = true;
      break;
    case BLU_PORT:
      _halHandle = g_halHandles->bluUartHandle;
      break;
    default:
      _halHandle = NULL;
      g_errorHandler->registerError(ErrorHandler::INVALID_OPTION_IN_SWITCH_STMT,
                                    __FILE__, __LINE__);
  }

  // begin listening for read input
  //! TODO: #224 Start reception once the interrupt callbacks are registered
  _readsEnabled = !writeOnly;
  if (_readsEnabled) {
    this->initiateRead();
  }
}

int SerialPortAsync::pushData(TRINGBUFF *buffer, uint8_t *data, int len)
{
  int space;

  if ( buffer->full && (buffer->head == buffer->tail)) {
    return 0;
  }

  space = SerialPortAsync::spaceAvailable(buffer);

  // no vacancy
  if ( len > space ) {
    return 0;
  }

  // vacancy sign is out, lets room the data
  if ( (len + buffer->head ) < buffer->size ) {
   memcpy(buffer->data + buffer->head, data, len);
   buffer->head += len;
  }
  else {
    int len1 = buffer->size - buffer->head;
    memcpy(buffer->data + buffer->head, data, len1);
    if ( (len - len1) > 0 ) {
      memcpy(buffer->data, data+len1, len - len1);
    }
    buffer->head = len - len1;
  }
  if ( buffer->head == buffer->tail ) {
    buffer->full = true;
  }
  else {
    buffer->full = false;
  }

  return len;
}

int SerialPortAsync::spaceAvailable(TRINGBUFF *buffer)
{
  if ( buffer->head < buffer->tail ) {
    return (buffer->tail - buffer->head); // tail is beyond the head
  }
  else {
    return( buffer->size - (buffer->head - buffer->tail)); // tail is behind the head
  }
}

int SerialPortAsync::popData(TRINGBUFF *buffer, uint8_t *data, int len)
{
  int dataavailable;
  int datatocopy;

  // no data in buffer
  if ( !buffer->full && (buffer->head == buffer->tail) ) {
    return 0;
  }

  if ( buffer->head > buffer->tail ) {
    dataavailable =  buffer->head - buffer->tail; // tail is beyond the head
  }
  else {
    dataavailable = buffer->size - (buffer->tail - buffer->head); // tail is behind the head
  }

  if ( len == 0 ) {
    datatocopy = dataavailable; // if len = 0 then get all the data in the buffer
  }
  else {
    if ( dataavailable > len ) {
      datatocopy = len;
    }
    else {
      datatocopy = dataavailable;
    }
  }

  if ( (datatocopy + buffer->tail ) < buffer->size ) {
   memcpy(data, buffer->data + buffer->tail,  datatocopy);
   buffer->tail += datatocopy;
  }
  else {
    int len1 = buffer->size - buffer->tail;
    memcpy(data, buffer->data + buffer->tail, len1);
    if ( (datatocopy - len1) > 0 ) {
      memcpy(data + len1, buffer->data, datatocopy - len1);
    }
    buffer->tail = datatocopy - len1;
  }

  buffer->full = false;
  return datatocopy;
}


void SerialPortAsync::write(const char* text, int len, bool blocking)
{
  int writelen;

  // disable all interrupts except p0 (just motors)
  uint32_t oldBasePriority = __get_BASEPRI();
  uint32_t newBasePriority = 1U << (8 - __NVIC_PRIO_BITS);
  __set_BASEPRI(newBasePriority);


  writelen = len;

  if (blocking) {
    // wait for buffer to clear if necessary
    while(len > this->spaceAvailable(&_tx));
  }
  else {
    int spaceAvailable = this->spaceAvailable(&_tx);

    if ( len > spaceAvailable) {
      g_errorHandler->registerError(ErrorHandler::SERIAL_PORT_WRITE_BUFFER_FULL,__FILE__, __LINE__);
      writelen = spaceAvailable;
    }

    // if the uart is ready, just send the data
    if ( _halHandle->gState == HAL_UART_STATE_READY ) {
      if (_txEnable)
      {
        _txEnable->set();
      };
      if (_rxDisable)
      {
        _rxDisable->set();
      };
      memcpy(_writeBuffer,(uint8_t *) text,writelen);
      HAL_StatusTypeDef status = HAL_UART_Transmit_IT(_halHandle,_writeBuffer, writelen);
      if (status != HAL_OK) {
          g_errorHandler->registerError(ErrorHandler::HAL_UART_ERROR, __FILE__, __LINE__);
      }
    }
    else {
      pushData(&_tx, (uint8_t*) text, writelen);
    }
  }
  __set_BASEPRI(oldBasePriority);
  // if (!prim) {
  //   // __enable_irq();
  // }
}

void SerialPortAsync::writeStr(const char* str, bool blocking) {
  // for null-terminated strings
  this->write(str, strlen(str), blocking);
}

void SerialPortAsync::registerObserver(SerialPortObserver *observer) {
  _obs = observer;
}

void SerialPortAsync::charArrived_ISR() {


  if (_obs) {
    uint32_t processingTime = _timer->time();

    _obs->charArrived_ISR((char)_readBuffer[0]);

    processingTime = _timer->time() - processingTime;
    if( processingTime > _maxProcessingTime ){
      _maxProcessingTime = processingTime;
    }

  }
  _receivedByteCount++;
  this->initiateRead();
}

void SerialPortAsync::writeTransmitCompleted_ISR()
{
  int len = 0;
  // is there more data
  len = popData(&_tx, _writeBuffer,0);
  if ( len > 0 ) {
    HAL_StatusTypeDef status = HAL_UART_Transmit_IT(_halHandle, _writeBuffer, len);
    if (status != HAL_OK) {
      g_errorHandler->registerError(ErrorHandler::HAL_UART_ERROR, __FILE__, __LINE__);
    }
  }
  else {
    if (_txEnable)
    {
      _txEnable->reset();
    };
    if (_rxDisable)
    {
      _rxDisable->reset();
    }
  }
}

void SerialPortAsync::getErrorCounts(int& parityErrorCount,
                                int& noiseErrorCount,
                                int& frameErrorCount,
                                int& readOverrunErrorCount,
                                int& unknownErrorCount) {
  parityErrorCount      = _parityErrorCount;
  noiseErrorCount       = _noiseErrorCount;
  frameErrorCount       = _frameErrorCount;
  readOverrunErrorCount = _readOverrunErrorCount;
  unknownErrorCount     = _unknownErrorCount;
}

void SerialPortAsync::resetErrorCounts()
{
    _errorISRcount = 0;
    _loggedErrorCount = 0;
    _parityErrorCount = 0;
    _noiseErrorCount = 0;
    _frameErrorCount = 0;
    _readOverrunErrorCount = 0;
    _unknownErrorCount = 0;
}

void SerialPortAsync::halErrorOccurred_ISR(uint32_t halErrorCode)
{
    //! TODO: #224 Clear the error flags and re-arm, without re-initialising
    HAL_UART_StateTypeDef const transmitState = _halHandle->gState;
    HAL_UART_DeInit(_halHandle); // Deinitialize UART
    HAL_UART_Init(_halHandle);   // Reinitialize UART

    /* The re-init marks the transmitter idle but leaves its interrupt enabled,
       so a transmit in progress gets its busy state back and carries on. */
    switch (transmitState)
    {
    case HAL_UART_STATE_BUSY_TX:
    case HAL_UART_STATE_BUSY_TX_RX:
        _halHandle->gState = transmitState;
        break;
    case HAL_UART_STATE_RESET:
    case HAL_UART_STATE_READY:
    case HAL_UART_STATE_BUSY:
    case HAL_UART_STATE_BUSY_RX:
    case HAL_UART_STATE_TIMEOUT:
    case HAL_UART_STATE_ERROR:
        break;
    }

    if (halErrorCode)
    {
        _lastUartError = halErrorCode;
    }

    _errorISRcount++;

#ifdef LOGIC_ANALYZER_DEBUG
    _testSync->on();
#endif

    // make a note of the error and clear it; note that the errorCode may contain
    //   more than one error
    bool errorTypeUnknown = true;
    if (halErrorCode & HAL_UART_ERROR_PE)
    {
        errorTypeUnknown = false;
        _parityErrorCount++;
        __HAL_UART_CLEAR_PEFLAG(_halHandle);
    }
    if (halErrorCode & HAL_UART_ERROR_NE)
    {
        errorTypeUnknown = false;
        _noiseErrorCount++;
        __HAL_UART_CLEAR_NEFLAG(_halHandle);
    }
    if (halErrorCode & HAL_UART_ERROR_FE)
    {
        errorTypeUnknown = false;
        _frameErrorCount++;
        __HAL_UART_CLEAR_FEFLAG(_halHandle);
    }
    if (halErrorCode & HAL_UART_ERROR_ORE)
    {
        errorTypeUnknown = false;
        _readOverrunErrorCount++;
        __HAL_UART_CLEAR_OREFLAG(_halHandle);
    }
    if (errorTypeUnknown)
    {
        _unknownErrorCount++;
        // this call is technically for the parity error flag, but it will clear
        //   all error flags.  See its definition; see also the datasheet regarding
        //   how to clear the various UART error flags.
        __HAL_UART_CLEAR_PEFLAG(_halHandle);
    }

    // HAL_UART_Init above marks reception idle, so it is re-armed here.
    if (_readsEnabled)
    {
        initiateRead();
    }

    g_errorHandler->registerError(ErrorHandler::HAL_UART_ERROR, __FILE__, __LINE__);

#ifdef LOGIC_ANALYZER_DEBUG
    // This is only used for debugging with logic analyzer.
    _timer->delay_us(5);
    _testSync->off();
#endif
}

void SerialPortAsync::logNewErrors(char const *portName)
{
    unsigned int const count = _errorISRcount;
    if (count != _loggedErrorCount)
    {
        g_sysMon->printf("%s serial port errors: %u (+%u), last code 0x%02x, parity %d noise %d"
                         " frame %d overrun %d no code %d\r",
                         portName, count, count - _loggedErrorCount, static_cast<unsigned int>(_lastUartError),
                         _parityErrorCount, _noiseErrorCount, _frameErrorCount, _readOverrunErrorCount,
                         _unknownErrorCount);
        _loggedErrorCount = count;
    }
}

//
// private
//

void SerialPortAsync::initiateRead()
{
  if (_halHandle) {
    HAL_StatusTypeDef status;
    status = HAL_UART_Receive_IT(_halHandle, (uint8_t*)_readBuffer, 1);
    if (status != HAL_OK) {
      g_errorHandler->registerError(ErrorHandler::HAL_UART_ERROR, __FILE__, __LINE__);
    }
  }
}

