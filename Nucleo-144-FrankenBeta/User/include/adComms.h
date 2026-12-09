// ---------------------------------------------------------------------------
// adComms.h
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
#include "modbus.h"
#include "adam.h"

class adComms {
public:
// -- init comm sequence
enum AD_Seq {
  AD_Reset = 0,
  AD_Version,
  AD_Poll,
};

// -- tx messages
enum AD_Cmd {
  AD_Vers = 0,
  AD_Start,
  AD_Stop,
  AD_Speed,
};

  adComms(FifoParser *, ResponseWriter *, Adam *);
  ~adComms() {};

  bool commStatus();
  void commString(char *commStr);

  void msgPump();
  bool txPollTask();
  AD_Seq getSeq() { return _txSeq; };
  bool txCmd(enum AD_Cmd, uint8_t adr = 0, uint16_t val = 0);

  bool isRunning(uint8_t adr = 0);

private:
  static const uint8_t _qSize = 8;
  static const uint32_t _rxTimeout = 40000;


  FifoParser *_rxParser;
  ResponseWriter *_txWriter;
  Switch *_debugIO;
  uint8_t _txAdr, _rxAdr;
  AD_Seq _txSeq;
  
  bool _txFlag;
  uint8_t _rdPtr, _wrPtr;
  Token *cmdList;
  uint8_t *cmdAdr;

  void rxParseMsg();
  bool pushMsg(char *str, uint8_t adr, int len = 0);
  void txMsg(Token t);
};
