// ---------------------------------------------------------------------------
// mbComms.h
//    
// Description: singleton interface to vfd.
//
// Created: 2/15/2017
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "cmd.h"
#include "fifoParser.h"
#include "responseWriter.h"
#include "switch.h"
#include "modbusVFD.h"
//#include "modCommand.h"
#include "modCommandList.h"
#include "ModDevice.h"
//#include "adam.h"
#include "delayTimer.h"

class mbComms {
public:
// -- init comm sequence
  enum MB_Seq {
    MB_SeqReset = 0,
//    MB_Version,
//    MB_Poll,
    MB_SeqStatus1,
    MB_SeqStatus2,
    MB_SeqStatus3,
    MB_SeqStatus4,
    MB_SeqStatus5,
    MB_SeqMax,
    MB_Poll
  };

  enum MB_ErrorState {
    MB_OK = 0,
    MB_UNINITIALIZED = 1,
    MB_COMMERROR,
    MB_DEVERROR,
    MB_SWERROR,
    MB_TIMEOUT,
    MB_NOTPRESENT,
  };

  mbComms(FifoParser *, ResponseWriter *, Switch *);
  ~mbComms() {};
  int                     addNode(ModbusVFD::DevSelect, ModDevice *);
  int                     setRequestor(ModbusVFD::DevSelect, ModbusVFD::SimpleRequestor);
  int                     setObserver(ModbusVFD::DevSelect, ModbusVFD::SimpleObserver, void *parameter);

  bool                    getHertz(ModbusVFD::DevSelect,     int& hertz);
  bool                    getDirection(ModbusVFD::DevSelect, int& normal);

  bool                    getRPM(ModbusVFD::DevSelect,     float& rpm);
  bool                    getCurrent(ModbusVFD::DevSelect, float& current);
  bool                    getFreqFromRPM(ModbusVFD::DevSelect node, int &hz);
  bool                    getStatus1(ModbusVFD::DevSelect node, uint32_t &status);

  bool commStatus();
  void commString(char *commStr);

  void msgPump();
  bool txPollTask();
  //MB_Seq getSeq() { return _txSeq; };
  
  bool                   queueCommand(ModbusVFD::DevSelect, ModbusVFD::Command);
  bool                   queueCommand(ModbusVFD::DevSelect, ModbusVFD::Command, int);
  bool                   queueCommand(ModbusVFD::DevSelect, ModbusVFD::Command, float);
  bool                   queueRead(ModbusVFD::DevSelect, uint16_t regValue);
  bool                   queueWrite(ModbusVFD::DevSelect, uint16_t regNumber, ModValue val );
  bool                   queueOp(ModbusVFD::DevSelect, ModbusVFD::Command, uint16_t, ModValue val);
  uint16_t               getValueU16T(ModbusVFD::DevSelect node); 
  float                  getValueF32T(ModbusVFD::DevSelect node); 
  ModValue               getValue(ModbusVFD::DevSelect node); 

  MB_ErrorState          verifyDeviceRegsAfterBoot(ModbusVFD::DevSelect node);

  ModbusVFD::MessageRet  blockingRegisterRead( ModbusVFD::DevSelect, uint16_t registerNumber, ModValue * value );
  ModbusVFD::MessageRet  blockingRegisterWrite(ModbusVFD::DevSelect, uint16_t registerNumber, ModValue value );
  ModbusVFD::MessageRet  blockingFlush( );
  void                   blockingDelay( uint16_t secs );
  
  bool                   isRunning(ModbusVFD::DevSelect select); 
  int                    getSetSpeed(ModbusVFD::DevSelect select); 
  int                    getLastCommand(ModbusVFD::DevSelect node, ModbusVFD::Command *cmd, uint16_t *reg); 

  void                   disableErrorLogging(bool const disable){ _disableErrorLogging = disable; };
  void                    setMaximumSpeed(ModbusVFD::DevSelect select, const int);

  MB_Seq getSeq() { return MB_Poll/*_txSeq*/; };
  int  initialize();
  int  initializeDevices();
  bool initialized() { return _inited; }
  void deInitialize() { _inited = false;};
  int  _debugCounter;
 
private:
  static const uint8_t _qSize = 8;
  static const uint32_t _rxTimeout_uS = 200000;
  static const uint32_t MAX_REG = 50;
  Token _txToken;
  int _rcounter;

  FifoParser *_rxParser;
  ResponseWriter *_txWriter;
  Switch *_debugIO;
  uint8_t _txAdr, _index;
  bool _inited;
  int /*ModbusVFD::DevSelect*/ _pollId;
  MB_Seq _txSeq;
  ModDevice* _mbDev[ModbusVFD::MAX_NODES];

  bool _noErrorLog;
  bool _receiving;
  uint32_t _lastRxEnd_uS;
  uint32_t _devErrCnt = 0;
  uint32_t _commErrCnt = 0;
  uint32_t _timeoutCnt = 0;

  ModCommand     _modCmdAlloc[_qSize];   // harvested and managed in lists
  ModCommandList _qCmdEmpties;
  ModCommandList _qCmdPending;
  
  void rxParseMsg();
  bool pushMsg(char *str, uint8_t adr, int len = 0);
//  void txMsg(Token t);
  void txPacket(uint8_t * packet, int length);
  int startDevice(ModbusVFD::DevSelect);
  bool getCfgPair(ModbusVFD::DevSelect node, int index, uint16_t * reg, ModValue * val);

  void logPacket(int, uint32_t);
  void logCommand(ModCommand *);
  enum BlockingState { BS_QUEUE, BS_TRANSMITTING, BS_WAITING, BS_DONE };

  bool _disableErrorLogging;
  bool _overrideErrorLogging;
  DelayTimer *_delayTimer;
  DigitalOutput *_debugSync;
};
