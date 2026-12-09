// ---------------------------------------------------------------------------
// adComms.cpp
//    
// Created: 2/15/2017
// ---------------------------------------------------------------------------

#include <stdio.h>
#include <string.h>
#include "adComms.h"
#include "systemMonitor.h"
#include "adam.h"

//#define AD_DEBUG_TX
//#define AD_DEBUG_RX

// Really sort of silly to keep this array when core of code can't support
// more than one....
static Adam *_device[Adam::txNumAdr];

adComms::adComms(
    FifoParser *msgReader, 
    ResponseWriter *msgWriter, 
    Adam *device)
  : _rxParser(msgReader), 
    _txWriter(msgWriter), 
    _debugIO(NULL),
    _txAdr(_device[_txAdr]->txNumAdr-1), _txSeq(AD_Reset)
{
  _txFlag = false;
  _rdPtr = _wrPtr = 0;
  cmdList = new Token[_qSize];
  cmdAdr = new uint8_t[_qSize];

  for (int i=0; i<_device[_txAdr]->txNumAdr; i++) {
    _device[i] = device;
  }
}
bool adComms::commStatus()
{
  bool ok = true;

  for (int i=0; i<_device[_txAdr]->txNumAdr; i++) {
    if (_device[i]->present() == false) {
      ok = false;
    }
  }

  return ok;
}

void adComms::commString(char *commStr)
{
  for (int i=0; i<_device[_txAdr]->txNumAdr; i++) {
    strcat(commStr, _device[i]->present() ? "1" : "0");
  }
}

void adComms::rxParseMsg()
{
  bool ok = true;
  int len = _rxParser->strlen();
  const char *str = _rxParser->string();
  if(str[0] != '>'){    // Response should always start with this
    ok = false;
  }

  if (!ok) {
#ifdef AD_DEBUG_RX
    g_sysMon->printf( "MB:Invalid Resp!");
    _rxParser->clear();
#endif
  }else{
    _device[_txAdr]->resultStr( str, len );
    _rxParser->clear();
  }


#ifdef AD_DEBUG_RX
  g_sysMon->printf( "AD:%s\r\n", str);
#endif
}

void adComms::msgPump()
{
  static uint32_t rxTime;
  uint32_t nowTime = DelayTimer::time();

  if (!_txFlag) {
    if (_rdPtr != _wrPtr) {
      _rxAdr = cmdAdr[_rdPtr];
      txMsg(cmdList[_rdPtr]);
      _rdPtr = (_rdPtr+1) & (_qSize-1);
      _txFlag = true;
      rxTime = nowTime;
      if (_debugIO != NULL) { _debugIO->enable(); }
    }
  }
  else {
    if ((nowTime - rxTime) >= _rxTimeout) {
      if (_rxParser->strlen() >= _device[_txAdr]->mbRdRespLen) { // minimum length?
        rxParseMsg();
        _device[_rxAdr]->present(true);
      }
      else {
        _device[_rxAdr]->present(false);
      }
      _txFlag = false;
      if (_debugIO != NULL) { _debugIO->disable(); }
    }
  }
}

bool adComms::txPollTask()
{
  bool txFlag = false;
  char cmdStr[Comms::commStrLen];

  // next address
  if (++_txAdr >= _device[_txAdr]->txNumAdr) {
    _txAdr = 0;
  }

  if ((_txSeq < AD_Poll) && (_txAdr == 0)) { // DMD mbSeq++?
    if (_txSeq == AD_Reset)
      _txSeq = AD_Version;
    else if (_txSeq == AD_Version)
      _txSeq = AD_Poll;
  }
  // what shall we send?
  switch (_txSeq) {
  case AD_Reset:
  case AD_Version:
  case AD_Poll:
  default:
    _device[_txAdr]->pollCmd(cmdStr);
    txFlag = pushMsg(cmdStr, _txAdr, _device[_txAdr]->mbTxMsgLen);
    break;
  }

  return txFlag;
}

bool adComms::txCmd(enum AD_Cmd cmd, uint8_t adr, uint16_t val)
{
  char cmdStr[Comms::commStrLen];

  if( _device[adr]->doCommand( cmd, cmdStr, val ) == false){
    return false;
  }
  return pushMsg(cmdStr, adr, _device[_txAdr]->mbTxMsgLen);
}

bool adComms::pushMsg(char *str, uint8_t adr, int len)
{
  if (len == 0) {
    len = strlen(str)+1; // add null
  }
  cmdList[_wrPtr].clear();
  for (int i=0; i<len; i++) {
    cmdList[_wrPtr].addChar(str[i]);
  }
  cmdAdr[_wrPtr] = adr;
  _wrPtr = (_wrPtr+1) & (_qSize-1);

  return true;
}

void adComms::txMsg(Token t)
{
  Response response;

  response.setStrVal(t.string(), _device[_txAdr]->mbTxMsgLen); //DMD
  _txWriter->sendData(response);

#ifdef AD_DEBUG_TX
  char cmdStr[Comms::commStrLen];

  memcpy(cmdStr, t.string(), _device[_txAdr]->mbTxMsgLen);
  if (cmdStr[3] != _device[_txAdr]->mbRdStatus) // skip poll msg
  {
    g_sysMon->printf( "%d\r", cmdStr[3]);

  }
#endif
}

bool adComms::isRunning(uint8_t adr)
{
  return _device[adr]->isRunning();
}
