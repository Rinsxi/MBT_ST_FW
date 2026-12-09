// ---------------------------------------------------------------------------
// spi.cpp
//    
// Created: 12/7/2015
// ---------------------------------------------------------------------------

#include "spi.h"
#include "halHandles.h"
#include "hardwareDefines.h"
#include "tempSensor.h"

/*
  Code may get messy if we want to handle two configurations!
    PW: 4-channel w/o mux      10Hz
    OC: 8-channel w/ mux       1.25Hz

    'Gemini' 12-channel system (PW + OC board)
    - sample single channel from OC board and all channels from PW board at the same time
 */

extern HalHandles*   g_halHandles;

Spi::Spi()
  : _statusOfLastRead(SUCCESS),
    _gemini(0),
    _address(0)
{
  // for now we only have one SPI bus in the system.  If more are needed
  //   add a 'Name' argument to the constructor where Name is a public enum
  //   containing SPI3, SPI4, etc. -- whichever SPI buses are used.  (See
  //   pattern used in I2c class.)
  //
  _halHandle = g_halHandles->spi3BusHandle;
  // all cs are active low!
  _chipSelect1 = new DigitalOutput(DigitalOutput::SPI_CS1);
  _chipSelect1->set();
  _chipSelect2 = new DigitalOutput(DigitalOutput::SPI_CS2);
  _chipSelect2->set();
  _chipSelect3 = new DigitalOutput(DigitalOutput::SPI_CS3);
  _chipSelect3->set();
  _chipSelect4 = new DigitalOutput(DigitalOutput::SPI_CS4);
  _chipSelect4->set();
  _chipSelect5 = new DigitalOutput(DigitalOutput::SPI_CS5);
  _chipSelect5->set();
  _muxAD0 = new DigitalOutput(DigitalOutput::SPI_AD0);
  _muxAD1 = new DigitalOutput(DigitalOutput::SPI_AD1);
  _muxAD2 = new DigitalOutput(DigitalOutput::SPI_AD2);
  _muxENA = new DigitalOutput(DigitalOutput::SPI_MUX);
  setMux();
}

Spi::Status Spi::initiateRead() {
  Status status;

  resetCS();

  HAL_StatusTypeDef halStatus = HAL_SPI_Receive_IT(_halHandle, _readBuffer, _kReadBufferSize);
  if (halStatus != HAL_OK) {
    // if attempt to initiate the read fails, it's likely that neither the
    //    'read complete' nor 'error occurred' interrupts will occur;
    //    clean up and put in a dummy value of zero for 'last read value'
    setCS();
    _gemini = 0;
    _statusOfLastRead = FAIL;
    status = FAIL;
  } else {
    status = SUCCESS;
  }
  return status;
}

void Spi::readCompleted_ISR() {
  setCS();
  _statusOfLastRead = SUCCESS;

if (_gemini > 0) {
#if 0 // Eliminate warning
  uint8_t adr = _address;
    adr = TempSensor::TEMP_BANK_SIZE + _gemini - 1;
#endif
  }
  // this looks a little ugly but keeps it all in the spi code ...
  uint32_t tempData = (_readBuffer[3] << 0) | (_readBuffer[2] << 8) | (_readBuffer[1] << 16) | (_readBuffer[0] << 24);
  
//  TempSensor::setData(adr, tempData);

  // +JME Massage the data then drop out of range readings
  uint32_t data = tempData;
  uint32_t temp;
  if(data & 0x80000000) {
    temp = ((data >> 18) & 0x000003FFF) | 0xC000;
  } else {
    temp = (data >> 18) & 0x000003FFF;
  }
  temp /= 2; // units = 0.5 oC
#if 0 // BF Only remove the update now
  if ((temp < 2000) && (temp > 0)) {
    TempSensor::setData(adr, tempData);
  }
#endif
  
  
  if (_gemini == 0) {
    _gemini = 4;
    initiateRead();
  }
  else if (--_gemini > 0) {
    initiateRead();
  }
  else {
    setMux(); // get ready for next address
  }
}

void Spi::readErrorOccurred_ISR(uint32_t halErrorCode) {
  // for now just note that the operation has failed; if more detailed
  //   diagnostics are needed at some point, the Status enum can be expanded
  //   to contain the various types of possible SPI failures (the possible
  //   values of halErrorCode)
  setCS();
  _gemini = 0;
  _statusOfLastRead = FAIL;
}

void Spi::setMux() {
  if (++_address >= TempSensor::TEMP_BANK_SIZE) {
    _address = 0;
  }

  if (_address & 0x04) {
    _muxAD2->set();
  } else {
    _muxAD2->reset();
  }
  if (_address & 0x02) {
    _muxAD1->set();
  } else {
    _muxAD1->reset();
  }
  if (_address & 0x01) {
    _muxAD0->set();
  } else {
    _muxAD0->reset();
  }
  _muxENA->set();
}

void Spi::setCS() {
  switch (_gemini) {
    case 4:
      _chipSelect4->set();
      break;
    case 3:
      _chipSelect5->set();
      break;
    case 2:
      _chipSelect2->set();
      break;
    case 1:
      _chipSelect3->set();
      break;
    default:
      _chipSelect1->set();
      break;
  }
}

void Spi::resetCS() {
  switch (_gemini) {
    case 4:
      _chipSelect2->set();
      _chipSelect3->set();
      _chipSelect4->reset();
      _chipSelect5->set();
      break;
    case 3:
      _chipSelect2->set();
      _chipSelect3->set();
      _chipSelect4->set();
      _chipSelect5->reset();
      break;
    case 2:
      _chipSelect2->reset();
      _chipSelect3->set();
      _chipSelect4->set();
      _chipSelect5->set();
      break;
    case 1:
      _chipSelect2->set();
      _chipSelect3->reset();
      _chipSelect4->set();
      _chipSelect5->set();
      break;
    default:
      _chipSelect1->reset();
      break;
  }
}
