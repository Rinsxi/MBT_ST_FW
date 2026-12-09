// ---------------------------------------------------------------------------
// mbComms.cpp
//    
// Created: 2/15/2017
// Refactored 8/16/2019 Copenhagen
//                Engineering Debt: hard coded 2 modDevices in constructor
//                Added ModMessage Queue ... looks like:
//                ----------------------------------------
//                   | cmdx  | cmdy | cmdz |empty|empty|
//                ----------------------------------------
//     pop(next_to_send) ^                    ^
//     push(last_to_send), returns "empty"    ^
//
//     added error handling to stub off in the case of error.
//                                   
// ---------------------------------------------------------------------------

#include <stdio.h>
#include <string.h>
#include "mbComms.h"
#include "systemMonitor.h"
#include "errorHandler.h"
#include "delayTimer.h"
#include "modbusVFD.h"
#include "modCommandList.h"

extern ErrorHandler* g_errorHandler;

mbComms::mbComms(
    FifoParser *msgReader, 
    ResponseWriter *msgWriter, 
    Switch *debug
    )
  : _rxParser(msgReader), 
    _txWriter(msgWriter),
    _inited(false),
    _qCmdPending(),
    _qCmdEmpties(),	
    _txAdr(0),
    _txSeq(MB_SeqReset),
    _pollId(ModbusVFD::MAIN_BLOWER),
    _debugIO(debug),
    _disableErrorLogging(false),
    _index(0),
    _rcounter(0),
    _noErrorLog(false),
    _delayTimer(new DelayTimer),
    _overrideErrorLogging(_disableErrorLogging)
{ 

  for (int i=0; i< ModbusVFD::MAX_NODES; i++) {
    _mbDev[i] = NULL;  // not valid as an entry, but used as placeholder, and changed to new ModDevice() during initialize.
  }
  _receiving = false;
  for(int i=0; _qSize > i; i++) {          //establish initial linked list of empties.
    _modCmdAlloc[i]._cmdIndex = ModbusVFD::NONE;
    _qCmdEmpties.push(&_modCmdAlloc[i]);
  }
  _lastRxEnd_uS = DelayTimer::time();

  _debugCounter = 0;

  _debugSync = new DigitalOutput( DigitalOutput::DEBUG_SYNC );
}


//-------------------------------------------------------------------
//
//  Dynamic Setup
//
int mbComms::addNode(ModbusVFD::DevSelect index, ModDevice * nodePtr) 
{
    if (index >= ModbusVFD::MAX_NODES)
      return -1;

    _mbDev[index] = nodePtr;	
    return 0;
}

int mbComms::setObserver(ModbusVFD::DevSelect index, ModbusVFD::SimpleObserver observer, void *parameter)
{
    if (index >= ModbusVFD::MAX_NODES) return -1;

    if (NULL != _mbDev[index])
    {
      _mbDev[index]->_observer = observer;
      _mbDev[index]->_observerParam = parameter;
    }
    return 0;
}


int mbComms::setRequestor(ModbusVFD::DevSelect index, ModbusVFD::SimpleRequestor requestor)
{
    if (index >= ModbusVFD::MAX_NODES) return -1;

    if (NULL != _mbDev[index])
    {
      _mbDev[index]->_requestor = requestor;
    }
    return 0;
}


bool mbComms::getHertz(ModbusVFD::DevSelect node, int &hzptr) 
{                                     //returns true if data has been refreshed since last read
  return (NULL == _mbDev[node] ? false : _mbDev[node]->getHz( hzptr ));
}

//-------------------------------------------------------------------
//
//
bool mbComms::getCurrent(ModbusVFD::DevSelect node, float &current)
{                                     //returns true if data has been refreshed since last read
  return (NULL == _mbDev[node] ? false : _mbDev[node]->getCurrent( current ));
}

//-------------------------------------------------------------------
//
//
bool mbComms::getRPM(ModbusVFD::DevSelect node, float &rpm)
{                                     //returns true if data has been refreshed since last read
  return (NULL == _mbDev[node] ? false : _mbDev[node]->getRPM( rpm ));
}

//-------------------------------------------------------------------
//
//

bool mbComms::getFreqFromRPM(ModbusVFD::DevSelect node, int &hz)
{                                     //returns true if data has been refreshed since last read
  return (NULL == _mbDev[node] ? false : _mbDev[node]->getFreqFromRPM( hz ));
}


//-------------------------------------------------------------------
//
//
bool mbComms::getStatus1(ModbusVFD::DevSelect node, uint32_t &status)
{                                     //returns true if data has been refreshed since last read
  return (NULL == _mbDev[node] ? false : _mbDev[node]->getStatus1( status ));

}

//-------------------------------------------------------------------
//
//
bool mbComms::getDirection(ModbusVFD::DevSelect node, int &nzptr) 
{                                     //returns true if data has been refreshed since last read
  return (NULL == _mbDev[node] ? false : _mbDev[node]->getDir( nzptr ));
}

//-------------------------------------------------------------------
//
//
void mbComms::setMaximumSpeed(ModbusVFD::DevSelect node, int const val){
  if(_mbDev[node]){
    _mbDev[node]->setMaximumSpeed(val);
  }
}


//-------------------------------------------------------------------
// main entry points for 'normal' operations
//  
bool mbComms::queueCommand(ModbusVFD::DevSelect index, ModbusVFD::Command cmd)
{
  return queueOp(index, cmd, 0xffff, ModValue(0));
}
  
bool mbComms::queueCommand(ModbusVFD::DevSelect index, ModbusVFD::Command cmd, int val)
{
  return queueOp(index, cmd, 0xffff, ModValue(val));
}
  
bool mbComms::queueCommand(ModbusVFD::DevSelect index, ModbusVFD::Command cmd, float val)
{
  return queueOp(index, cmd, 0xffff, ModValue(val));
}
  
bool mbComms::queueRead(ModbusVFD::DevSelect index, uint16_t reg)
{
  if (_mbDev[index]->getRegisterType(reg) == ModValue::MV_F32T)
    return queueOp(index, ModbusVFD::READ, reg, ModValue((float) 0.0) );
  else
    return queueOp(index, ModbusVFD::READ, reg, ModValue(0) );
}
          
bool mbComms::queueWrite(ModbusVFD::DevSelect index, uint16_t reg, ModValue val)
{
  return queueOp(index, ModbusVFD::WRITE, reg, val );
}

//--------------------------------------------------------------------
//  full param list
//
bool mbComms::queueOp(ModbusVFD::DevSelect index, ModbusVFD::Command cmd, uint16_t reg, ModValue val)
{
  ModCommand * messPtr;

  if( MB_NOTPRESENT == _mbDev[index]->_errorState ){
    return false;
  }

  if (_qCmdEmpties.empty()) {
    g_sysMon->printf( " VFD%1d:Error command queue full. cnt[timeout=%d devError=%d comErr=%d]\r", index, _timeoutCnt, _devErrCnt, _commErrCnt);

    _mbDev[index]->_errorState = MB_SWERROR;

    _debugSync->on();
    _delayTimer->delay_us( 3 );
    _debugSync->off();

    return false;
  }
  messPtr = _qCmdEmpties.pop();
  messPtr->_nodeIndex       = index;
  messPtr->_cmdIndex        = cmd;
  messPtr->_pendingRegister = reg;
  messPtr->_pendingValue    = val;
  messPtr->_noErrorLogging  = _overrideErrorLogging;
  _qCmdPending.push(messPtr);
  return true;
}



bool mbComms::txPollTask()
{
  bool workDone = false;

  if (_inited) 
  {
    if (ModbusVFD::MAX_NODES <= _pollId) 
      _pollId = 0;

    if (_mbDev[_pollId]->isNull()) 
    {
      workDone = true;
    }
    else 
    {
        switch (_pollId) {
        case ModbusVFD::MAIN_BLOWER:
        case ModbusVFD::DRUM_AGITATOR:
                        switch (_txSeq) {
                        case MB_SeqStatus1:
                                            queueCommand(ModbusVFD::DevSelect(_pollId), ModbusVFD::GETSPEED);
                                            _txSeq = MB_SeqStatus2;
                                            break;
                        case MB_SeqStatus2:
                                            //TODO. GETDIRECTION pulls the status2 register. We should change this
                                            // So it uses status2 name.
                                            queueCommand(ModbusVFD::DevSelect(_pollId), ModbusVFD::GETDIRECTION);
                                            _txSeq = MB_SeqStatus3;
                                            break;
                        case MB_SeqStatus3:
                                            queueCommand(ModbusVFD::DevSelect(_pollId), ModbusVFD::STATUS);
                                            _txSeq = MB_SeqStatus4;
                                            break;
#if 0
                        case MB_SeqStatus4:
//                                            queueCommand(ModbusVFD::DRUM_AGITATOR, ModbusVFD::STATUS2);
                                            _txSeq = MB_SeqStatus5;
                                            break;
#endif
                        case MB_SeqStatus4:
                                            queueCommand(ModbusVFD::DevSelect(_pollId), ModbusVFD::GETCURRENT);
                                            _txSeq = MB_SeqStatus5;
                                            break;
                        case MB_SeqStatus5:
                                            queueCommand(ModbusVFD::DevSelect(_pollId), ModbusVFD::GETRPM);
                        case MB_SeqReset: 
                        default: 
                                              _txSeq = MB_SeqStatus1;
                                              workDone = true;
                                              break;
                          }
                        break;
        case ModbusVFD::WATLOW_LIMITER:  // Null case trapped above.
                   if (NULL != _mbDev[_pollId]->_requestor){
                     workDone = _mbDev[_pollId]->_requestor();  // returns false if more slices needed.
                   }
                 break;
        default:
          g_errorHandler->registerError(ErrorHandler::INVALID_OPTION_IN_SWITCH_STMT,
                                           __FILE__, __LINE__);

        }
    }
    if (workDone) _pollId++;
  }
  return true;
}

//---------------------------------------------------------------------
// message pump, manages the modbus/RS-485 timeslices
//



void mbComms::msgPump()
{
  uint32_t nowTime_uS = DelayTimer::time();
  uint32_t waiting_uS = 0;
  ModCommand * cmdPtr;
  ModbusVFD::MessageRet rcode = ModbusVFD::MSG_WAITING;
  ModbusVFD::RValue startReturn;
  uint8_t tmpPacket[Comms::commStrLen];
  int received;
  uint32_t gap_uS;   // forced idle between packets

  if (!_receiving) {             // are we already engaged in modbus transaction ? 
    gap_uS = Constants::mbPacketGap_uS(Config::id());   // forced idle between packets
    if ((nowTime_uS - _lastRxEnd_uS) >= gap_uS) 
    {
      if (not _qCmdPending.empty()) {
        cmdPtr = _qCmdPending.pop();
        _index = cmdPtr->_nodeIndex;
        if( !(cmdPtr->_cmdIndex == ModbusVFD::NONE || cmdPtr->_cmdIndex == ModbusVFD::UNKNOWN || MB_NOTPRESENT == _mbDev[_index]->_errorState ) ){
          _index = cmdPtr->_nodeIndex;
          _noErrorLog = cmdPtr->_noErrorLogging;
          logCommand(cmdPtr);
          startReturn = _mbDev[_index]->startCommand( cmdPtr ); // preps ModDevice::lastPacket & response lengths
          if( ModbusVFD::SUCCESS != startReturn)   // do we have a valid command ? 
          {
            g_sysMon->printf( "[Modbus:Error command(%d/%d) failed to prepare]"
                                               , _index, cmdPtr->_cmdIndex ); 
            return;  // abandon
          }
          _rxParser->clear();
          _receiving = true;
          _mbDev[_index]->_txStart_uS = nowTime_uS;   // postmortem debug breadcrumbs
          _mbDev[_index]->_rxEnd_uS = 0;
          txPacket(_mbDev[_index]->_lastPacket, _mbDev[_index]->_lastPacketLength); // pass in ModCommand class
        }
        cmdPtr->_cmdIndex = ModbusVFD::NONE;
        _qCmdEmpties.push(cmdPtr);  // reclaim buffer
        if (_debugIO != NULL) { _debugIO->enable(); }
      }
      // no work to do...
    }   // packet gap stall
    else
    {
    }
  } 
  else 
  {
    received = _rxParser->strlen();
    if (received) {
      memcpy(tmpPacket, _rxParser->string(), received);
      rcode = _mbDev[_index]->checkResult( (uint8_t const *) tmpPacket, received);
    }
    else
      rcode = ModbusVFD::MSG_WAITING;
 
    if (ModbusVFD::MSG_WAITING == rcode) 
    {
      waiting_uS = nowTime_uS - _mbDev[_index]->_txStart_uS;
      if ( waiting_uS >= _rxTimeout_uS)
      {
        DelayTimer ticker;
        ticker.delay_ms(10);   // leave room for isr when using ice
        rcode = ModbusVFD::MSG_TIMEOUT;
      }
    }
    switch (rcode) {
      case ModbusVFD::MSG_OK:
      case ModbusVFD::MSG_DEVERROR:
           _mbDev[_index]->present(true);
           _receiving = false;
           if( rcode == ModbusVFD::MSG_DEVERROR){
             _devErrCnt++;
           }
         //_rxParser->clear();  ISR buffer is cleared as part of next tx above
           break;
      default:
      case ModbusVFD::MSG_TIMEOUT:   
           _receiving = false;            // NB: no break, dropthrough
      case ModbusVFD::MSG_COMMERROR: 
          _rxParser->clear();     // flush through to usefullness or timeout.

          if( rcode == ModbusVFD::MSG_TIMEOUT){
             _timeoutCnt++;
           }else if( rcode == ModbusVFD::MSG_COMMERROR){
             _commErrCnt++;
           }

          break;
      case ModbusVFD::MSG_WAITING:   
          break; //just loop and wait for more chars.
    }

    if (!_receiving) // closure on receiving ending...
    {
      int len = _rxParser->strlen(); 
      len = _rxParser->strlen(); 
      memcpy(_mbDev[_index]->_lastAck, _rxParser->string(), len);
      _mbDev[_index]->_lastAck[len]= '\0';
      _mbDev[_index]->_lastAckCode = rcode;
      getValue((ModbusVFD::DevSelect) _index);   //loads _lastValue, harmless if write, useful if read.
      _mbDev[_index]->receiveComplete(rcode);
      _mbDev[_index]->_rxEnd_uS = nowTime_uS;
      _lastRxEnd_uS = nowTime_uS;

      while ((DelayTimer::time() - nowTime_uS ) < 4000) // 4mS Stall at end (extra stop bits)
        ;

      if (_debugIO != NULL) { _debugIO->disable(); }  // shut the door
      switch (rcode) {
        case ModbusVFD::MSG_OK:        break;
        case ModbusVFD::MSG_COMMERROR: _mbDev[_index]->_errorState = MB_COMMERROR;
                                       break;
        case ModbusVFD::MSG_DEVERROR:  _mbDev[_index]->_errorState = MB_DEVERROR;
                                       break;
        case ModbusVFD::MSG_TIMEOUT:   _mbDev[_index]->_errorState = MB_TIMEOUT;
                                       break;
        case ModbusVFD::MSG_WAITING: 
        default:                       _mbDev[_index]->_errorState = MB_SWERROR;
                                       break;
      }
      if (NULL != _mbDev[_index]->_observer){
        _mbDev[_index]->_observer(_mbDev[_index]->_observerParam);  // returns false if more slices needed.
      }
      if (not _noErrorLog) {
        logPacket(_index, waiting_uS);
      }
    }
  }  // msgPump -- receiving
}

//-------------------------------------------------
// Rx/Tx Services
//

// note assumes single word reads and writes
int mbComms::getLastCommand(ModbusVFD::DevSelect node, ModbusVFD::Command * cmd, uint16_t * reg) 
{
  if (NULL == _mbDev[node])  return -1; 
  if (_mbDev[node]->isNull()) return -2;
  *cmd = _mbDev[node]->_lastCmdIndex;
  *reg = ( (_mbDev[node]->_lastPacket[2]) << 8)
          |_mbDev[node]->_lastPacket[3];
  return 0;
}

ModValue mbComms::getValue(ModbusVFD::DevSelect node)
{
  uint16_t reg = ( (_mbDev[node]->_lastPacket[2]) << 8)
          |_mbDev[node]->_lastPacket[3];

  switch (_mbDev[node]->getRegisterType(reg)) {
    case ModValue::MV_U16T:
      _mbDev[node]->_lastValue = ModValue(getValueU16T(node));
      break;
    case ModValue::MV_F32T:
      _mbDev[node]->_lastValue = ModValue(getValueF32T(node));
      break;
    default:
      break;
  }
  return _mbDev[node]->_lastValue;
}

uint16_t mbComms::getValueU16T(ModbusVFD::DevSelect node) 
{
  uint16_t hold = (_mbDev[node]->_lastAck[3]) << 8;
  hold |= _mbDev[node]->_lastAck[4];
  return hold;
}

float mbComms::getValueF32T(ModbusVFD::DevSelect node) 
{   //CDAB = 3.4.1.2
  ModValue hold = ModValue((float) 0.0);
  hold._val.b4[0] = _mbDev[node]->_lastAck[4]; //5
  hold._val.b4[1] = _mbDev[node]->_lastAck[3]; //6
  hold._val.b4[2] = _mbDev[node]->_lastAck[6]; //3
  hold._val.b4[3] = _mbDev[node]->_lastAck[5]; //4
  return hold.getFloat();
}

//-----------  While not actually leveraged, the class response is integral 
void mbComms::txPacket(uint8_t * packet, int length)
{
  Response response;   //more debt left to deal with the over-reuse of response class
  response.setStrVal((const char *) packet, length);
  _txWriter->sendData(response);
}

bool mbComms::isRunning(ModbusVFD::DevSelect index)
{
  return _mbDev[index]->isRunning();
}

int mbComms::getSetSpeed(ModbusVFD::DevSelect index)
{
  return _mbDev[index]->getSetSpeed();
}

void mbComms::logCommand(ModCommand * cmdPtr)
{
  uint8_t enables = Constants::gs1VerboseMessages(Config::id());
  int index = cmdPtr->_nodeIndex;

  if (  ( ( Constants::VERBOSE_BLOWER & enables )&&( ModbusVFD::MAIN_BLOWER == index) )  
      ||( ( Constants::VERBOSE_AGITATOR&enables )&&( ModbusVFD::DRUM_AGITATOR == index) )  
      ||( ( Constants::VERBOSE_WATLOW & enables )&&( ModbusVFD::WATLOW_LIMITER == index) ) 
     )
  {
    switch (cmdPtr->_cmdIndex) {
      case ModbusVFD::START:   g_sysMon->printf(":START\r"); break;
      case ModbusVFD::STOP:    g_sysMon->printf(":STOP\r"); break;
      case ModbusVFD::FORWARD: g_sysMon->printf(":FORWARD\r"); break;
      case ModbusVFD::REVERSE: g_sysMon->printf(":REVERSE\r"); break;
      case ModbusVFD::GETSPEED:g_sysMon->printf(":GETSPEED\r"); break;
      case ModbusVFD::GETRPM:  g_sysMon->printf(":GETRPM\r"); break;
      case ModbusVFD::GETCURRENT:  g_sysMon->printf(":GETCURRENT\r"); break;
      case ModbusVFD::GETDIRECTION: g_sysMon->printf(":GETDIRECTION\r"); break;
      case ModbusVFD::SETSPEED:g_sysMon->printf(":SETSPEED:%d\r", cmdPtr->_pendingValue.getUInt16()); break;
      case ModbusVFD::WRITE:   g_sysMon->printf(":WRITE:%d\r", cmdPtr->_pendingRegister); break;
      case ModbusVFD::STATUS2:
      case ModbusVFD::STATUS:   break;
      case ModbusVFD::READ:    g_sysMon->printf(":READ:%d\r", cmdPtr->_pendingRegister); break;

      default:                 g_sysMon->printf(":UNKNOWN:cmd=%d\r", cmdPtr->_cmdIndex); break;
    } 
  }
}
     







void mbComms::logPacket(int index, uint32_t looptime)
{
  uint8_t enables = Constants::gs1VerboseMessages(Config::id());
  int remaining;

  if (  ( ( Constants::VERBOSE_BLOWER & enables )&&( ModbusVFD::MAIN_BLOWER == index) )  
      ||( ( Constants::VERBOSE_AGITATOR&enables )&&( ModbusVFD::DRUM_AGITATOR == index) )  
      ||( ( Constants::VERBOSE_WATLOW & enables )&&( ModbusVFD::WATLOW_LIMITER == index) ) 
     )
  {
    uint8_t * txPtr = _mbDev[index]->_lastPacket;
    uint8_t * rxPtr = _mbDev[index]->_lastAck;
    g_sysMon->printf(_mbDev[index]->name());

    switch (txPtr[1]) {
      case ModbusVFD::MB_RD_U16T_FUNC:
      //case ModbusVFD::MB_RD_F32T_FUNC:
      case ModbusVFD::MB_WR_U16T_FUNC:
                g_sysMon->printf(" Tx=%02x.%02x.%02x%02x.%02x%02x.%02x%02x ",
                    txPtr[0], txPtr[1], txPtr[2], txPtr[3],
                    txPtr[4], txPtr[5], txPtr[6], txPtr[7]);
                break;
      default:      g_sysMon->printf(" F Unknown");
      case ModbusVFD::MB_WR_F32T_FUNC:
                g_sysMon->printf(" Tx=%02x.%02x.%02x%02x.%02x%02x.%02x%02x.%02x%02x ",
                    txPtr[0], txPtr[1], txPtr[2], txPtr[3],
                    txPtr[4], txPtr[5], txPtr[6], txPtr[7],
                    txPtr[8], txPtr[9]);
                break;
    }
      //   node.func.count -- min 4 bytes after.
    switch (txPtr[1]) {
      case ModbusVFD::MB_WR_U16T_FUNC:
                                g_sysMon->printf(" Rx=%02x.%02x.%02x%02x.%02x%02x ",
                                  rxPtr[0], rxPtr[1], rxPtr[2], rxPtr[3],
                                  rxPtr[4], rxPtr[5]);
                              remaining = 0;
                              break;
      default:
                              g_sysMon->printf(" Rx=%02x.%02x.%02x.%02x%02x.%02x%02x ",
                                rxPtr[0], rxPtr[1], rxPtr[2], rxPtr[3],
                                rxPtr[4], rxPtr[5], rxPtr[6]);
                              remaining = rxPtr[2] - 2;
                              break;
    }
    int i = 0;
    if (remaining > 4) remaining = 4;  // limit
    while (remaining > 0)
    {
      g_sysMon->printf(".%02x%02x ", rxPtr[7+i], rxPtr[8+i]);
      i += 2; 
      remaining -= 2;
    }
    
    g_sysMon->printf(" (%d uSec)", looptime);

    switch( _mbDev[index]->_lastAckCode)
    {
      case ModbusVFD::MSG_OK:        g_sysMon->printf(" OK\r");
	                                   break;
      case ModbusVFD::MSG_COMMERROR: g_sysMon->printf(" VFD:Communications Sync ERROR\r"); 
                                     break;
      case ModbusVFD::MSG_DEVERROR:  g_sysMon->printf(" VFD:Device responded with ERROR\r");  
                                     break;
      case ModbusVFD::MSG_TIMEOUT:   g_sysMon->printf(" VFD:Timeout waiting for valid response\r");
                                     break;
      case ModbusVFD::MSG_WAITING: 
      default:                       g_sysMon->printf(" VFD:Unexpected return value from checkResponse ERROR\r"); 
                                     break;
    }
  }
  else
  {
    if (ModbusVFD::MSG_OK != _mbDev[index]->_lastAckCode)  // Error detected
    {
      g_sysMon->printf(_mbDev[index]->name());
      switch( _mbDev[index]->_lastAckCode)
      {
        case ModbusVFD::MSG_OK:        break;
        case ModbusVFD::MSG_COMMERROR: g_sysMon->printf(" VFD:Communications Sync ERROR\r"); 
                                       break;
        case ModbusVFD::MSG_DEVERROR:  g_sysMon->printf(" VFD:Device responded with ERROR\r");  
                                       break;
        case ModbusVFD::MSG_TIMEOUT:   g_sysMon->printf(" VFD:Timeout ERROR waiting for valid response\r");
                                       break;
        case ModbusVFD::MSG_WAITING: 
        default:                       g_sysMon->printf(" VFD:Unexpected return value from checkResponse ERROR\r"); 
                                       break;
      }
    }
  }
}

//-------------------------------------------------
// Blocking Calls for boot services
//
ModbusVFD::MessageRet mbComms::blockingFlush( )
{
     uint32_t startTime = DelayTimer::time();
    // uint32_t nowTime;
     BlockingState state = BS_QUEUE;
     
     while (BS_DONE != state)
     {
         msgPump();    // cycle the pump...
         switch (state) {
           case BS_QUEUE:
             if (_qCmdPending.empty()) {    // run the queue empty
               state = BS_TRANSMITTING;     // and wait for the transmit/response
             }
             break;
           case BS_TRANSMITTING:          //  
               if (not _receiving)  // something happened...
                 state = BS_DONE;
             break;
           default:
             break;
         }
     }
     return ModbusVFD::MSG_OK;
 }


ModbusVFD::MessageRet mbComms::blockingRegisterRead(ModbusVFD::DevSelect node, uint16_t registerNumber, ModValue *value )
{     
    for (int i=0; i< 10; i++)
     _mbDev[node]->_lastAck[i] = (uint8_t) 96+i;   // preload for debug

    queueRead(node, registerNumber);
    blockingFlush();
    *value = getValue(node);  
    return _mbDev[node]->_lastAckCode;
}


ModbusVFD::MessageRet mbComms::blockingRegisterWrite(ModbusVFD::DevSelect node, uint16_t registerNumber, ModValue value )
{
   queueWrite(node, registerNumber, value);
   blockingFlush();
   return _mbDev[node]->_lastAckCode;
}


void mbComms::blockingDelay(uint16_t secs) {
  DelayTimer tick;
    for (int i=0; i < secs; i++) {
      tick.delay_ms(1000);
      g_sysMon->printf(".");
    }
}

//-------------------------------------------------------------------------
mbComms::MB_ErrorState mbComms::verifyDeviceRegsAfterBoot(ModbusVFD::DevSelect node)
{
  ModbusVFD::MessageRet rcode = ModbusVFD::MSG_OK;
  mbComms::MB_ErrorState status = MB_OK;
  uint16_t reg;
  ModValue expected;
  ModValue found;
  int regCount = 0;
  bool wo_flag;

  for( regCount = 0; (expected = _mbDev[node]->getConfigVal(regCount)) , expected.getType() != ModValue::MV_EMPTY ; regCount++  )
  {

    if ( _mbDev[node]->getConfigInitFlag(regCount) )  // do we initialize, or is line a type declaration only.
    {
      reg = _mbDev[node]->getConfigReg(regCount);
      wo_flag = _mbDev[node]->getConfigWriteOnly(regCount);

      if (!wo_flag)
      {
        rcode = blockingRegisterRead(node, reg, &found);
        if (rcode == ModbusVFD::MSG_OK)
        {
          if (not expected.equals(found))
          {
            g_sysMon->printf("%s Unexpected register #0x%x found= %u expected= %u \r",
                                        _mbDev[node]->name(), reg, found.getUInt16(), expected.getUInt16());
            status = MB_DEVERROR;

          }
        }
        else
        {
          g_sysMon->printf("%s Error reading register #0x%x code=%u\r",  _mbDev[node]->name(), reg, rcode);
          status = MB_COMMERROR;
        }
      }
    }

  }

  return status;
}

//-------------------------------------------------------------------------
int mbComms::startDevice(ModbusVFD::DevSelect node) 
{
  int rcode = 0;
  uint16_t reg;
#define SLEN 10
  char fStr[SLEN];
  char eStr[SLEN];
#define BLEN 100
   
  ModValue expected;
  ModValue found;
  bool workToDo = true;
  int regCount = 0;
  bool wo_flag;
                      // register check/set loop  
  do {
    expected = _mbDev[node]->getConfigVal(regCount);
    workToDo = (ModValue::MV_EMPTY != expected.getType()); // empty is flag for table end.
    if (workToDo) {
      if ( _mbDev[node]->getConfigInitFlag(regCount) ) { // do we initialize, or is line a type declaration only.
      // initialize it
        reg = _mbDev[node]->getConfigReg(regCount);
        wo_flag = _mbDev[node]->getConfigWriteOnly(regCount);

        if (wo_flag) 
        {
          rcode = blockingRegisterWrite(node, reg, expected);
          g_sysMon->printf(".");
        }
        else
        {
          rcode = blockingRegisterRead(node, reg, &found);
          if (rcode != ModbusVFD::MSG_TIMEOUT) 
          {
            if (not expected.equals(found)) 
            {
              rcode = blockingRegisterWrite(node, reg, expected);
              if( Constants::gs1VerboseMessages(Config::id()) )
              {
                g_sysMon->printf("%s Unexpected register #0x%x found= %s expected= %s rewritten\n",
                         _mbDev[node]->name(), reg,
                         found.str(fStr,SLEN), expected.str(eStr, SLEN));
              }
              else
              {
                g_sysMon->printf("!");
              }
            }
          }
        }
      }

      if (rcode == ModbusVFD::MSG_TIMEOUT)
      {
        workToDo = false;
        _mbDev[node]->_errorState = MB_TIMEOUT;
      } else {
        _mbDev[node]->_errorState = MB_OK;
      }
    }
    regCount++;
  } while (workToDo && ( MAX_REG >= regCount ));  // all done
  return 0;
}
      

int mbComms::initialize() {     // nota bene - includes a msgPump loop

    g_sysMon->printf("[Initializing ModbusVFD "); 
    for (int i=0; i< ModbusVFD::MAX_NODES; i++) 
    {
      if (NULL == _mbDev[i])  // handle placeholder and find empty slots after addNode, change them to new ModDevice().
      {
        _mbDev[i] = new ModDevice();
        _mbDev[i]->_errorState = MB_NOTPRESENT;
      }
      else 
      {
         _mbDev[i]->_errorState = MB_UNINITIALIZED;
      }
    }
    // hail mary writes to make sure all devices turn off after hard reset (no full powercycle)
    
    _overrideErrorLogging = true;
    queueCommand(ModbusVFD::MAIN_BLOWER, ModbusVFD::STOP);
    queueCommand(ModbusVFD::DRUM_AGITATOR, ModbusVFD::STOP);
    _overrideErrorLogging = _disableErrorLogging;
    g_sysMon->printf("] ");
    return 0;
}



int mbComms::initializeDevices() {     // nota bene - includes a msgPump loop
    int rcode;
    int retval = 0;

    g_sysMon->printf("[Initializing MB-"); 
    for (int i=0; i< ModbusVFD::MAX_NODES; i++) {
      if( MB_NOTPRESENT != _mbDev[i]->_errorState){
        g_sysMon->printf(" ");
        g_sysMon->printf(_mbDev[i]->name());
        rcode = _mbDev[i]->initialize();
        if (0 != rcode) 
        {
          retval = rcode;
          g_sysMon->printf(" failed");
        }
        else
        {
          _mbDev[i]->_errorState = MB_OK;
        }

        rcode = startDevice((ModbusVFD::DevSelect) i);
        if (mbComms::MB_TIMEOUT == _mbDev[i]->_errorState) {
          g_sysMon->printf(" TIMEOUT-Check Comms ");
          retval = rcode;
        }
        else
        {
          rcode = _mbDev[i]->selftest();
          if (mbComms::MB_OK == rcode) 
          {
            g_sysMon->printf(" ok,");
                }
          else
          {
            g_sysMon->printf(" FAILED");
            retval = rcode;
          }
        }
      }
    }
    g_sysMon->printf("]\r");
    _inited = true;
    return retval;
}



bool mbComms::commStatus()
{
  bool ok = true;

  for (int i=0; i<ModbusVFD::MAX_NODES; i++) {
    if (_mbDev[i]){
      if ((false == _mbDev[i]->isNull()) 
          && (false == _mbDev[i]->present())) {
        ok = false;
      }
    } else {
      ok = false;
    }
  }
  return ok;
}


void mbComms::commString(char *commStr)
{
  for (int i=0; i<ModbusVFD::MAX_NODES; i++) {
    strcat(commStr, _mbDev[i]->present() ? "1" : "0");
  }
}

// eof
