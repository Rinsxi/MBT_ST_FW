// ---------------------------------------------------------------------------
// ModDevice.h
//    
// Description: modbus RTU node base class
//
// Created: 9/27/2016
// Refqctiored: 08/13/2019 Copenhagen
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "comms.h"
#include "modbusVFD.h"
#include "ModCommand.h"
#include "ModValue.h"

class mbComms;

class ModDevice : public Comms {
public:
  const static int     _mbStrMaxLen = Comms::commStrLen;

  // -- constants
  const static uint8_t _mbAddr = ModbusVFD::NODE_NONE; // set in device at manufacturing time
  // --
                        ModDevice();   // leave breadcrumbs for debugging
                        ~ModDevice() {};

  virtual ModbusVFD::RValue     startCommand( ModCommand * cmd );
  virtual ModbusVFD::MessageRet checkResult( const uint8_t *, int);
  virtual void                  receiveComplete( ModbusVFD::MessageRet);
  virtual int                   initialize()                    {return 0;};
  virtual int                   selftest()                      {return 0;};

  virtual bool                  isRunning()                     {return false;}
  
  virtual bool                  isNull()                        {return true; };
  virtual int                   getSetSpeed()                   {return -1; };
  virtual char *                name()                          {return "Null Dev"; };
  virtual bool                  getHz(int &hertz)               {hertz = 0; return false;};
  virtual bool                  getDir(int &norm)               {norm = 0;  return false;};
  virtual bool                  getRPM(float &rpm)              {rpm = 0; return false;};
  virtual bool                  getStatus1(uint32_t &status1)   {status1 = 0; return false;};
  virtual bool                  getCurrent(float &current)      {current = 0;  return false;};
  virtual bool                  getFreqFromRPM(int &hz)         {hz = 0;  return false;};
  virtual void                  setMaximumSpeed(int const val)  {return;};

  //--
  void                  clearRegisterLines();
  int                   addRegisterLine( uint16_t r, ModValue v, bool i) {return addRegisterLine(r,v,i,false);};
  int                   addRegisterLine( uint16_t, ModValue, bool, bool);
  ModValue::rType       getRegisterType( uint16_t );
  ModValue              getConfigVal( int row );
  uint16_t              getConfigReg( int row );
  bool                  getConfigInitFlag( int row );
  bool                  getConfigWriteOnly( int row );

  int                  constructTxMsg(uint8_t * cmdStr, int strLen, uint8_t devadr,
                                       ModbusVFD::Func func, uint16_t reg, ModValue param);

  // --
  ModbusVFD::Command    _lastCmdIndex; 
  uint16_t              _lastRegister; 
  ModValue              _lastValue; 

  int                   _lastAckExpLength;   // expected length
  int                   _lastAckErrLength;   // how long if there is an error

  uint8_t               _lastPacket[_mbStrMaxLen];
  int                   _lastPacketLength;
  ModbusVFD::RegType    _lastValueType;

  uint8_t               _lastAck[_mbStrMaxLen];
  int                   _lastAckLength;
  ModbusVFD::MessageRet _lastAckCode;
  
  uint32_t               _txStart_uS;
  uint32_t               _rxEnd_uS;
 
  int                    _errorState;

  static const int       MAX_REGLINES = 32;

  ModbusVFD::SimpleObserver   _observer;
  ModbusVFD::SimpleRequestor  _requestor;
  void                        *_observerParam;

private:
  struct RegLine {
    uint16_t              _reg;
    ModValue              _val;
    bool                  _initialize;
    bool                  _writeonly;
  };

  int                   getRowIndex(int row);
  uint16_t              CRC16 (const uint8_t *nData, uint16_t wLength);
 
  RegLine               _config[MAX_REGLINES];
};

