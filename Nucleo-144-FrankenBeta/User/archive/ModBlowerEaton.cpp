// ---------------------------------------------------------------------------
// Modbus Blower Eaton.cpp
//    
// Created: 8/12/2019
// ---------------------------------------------------------------------------

#include <stdio.h>
#include "constants.h"
#include "systemMonitor.h"
#include "mbComms.h"
#include "ModBlowerEaton.h"

ModBlowerEaton::ModBlowerEaton() : 
        _operation(0), 
        _speed(0)
{
        _observer = NULL;
        _requestor = NULL;
}


ModbusVFD::RValue ModBlowerEaton::startCommand( ModCommand * cmd )
{
    bool wr = true;
    uint16_t value = cmd->_pendingValue.getUInt16();
    _lastCmdIndex = cmd->_cmdIndex;

    switch( _lastCmdIndex ){
        case ModbusVFD::START:
            _operation = _operation | MBE_OPERATE;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                     ModbusVFD::MB_WR_U16T, MBE_WR_CMD, ModValue(_operation));
            break;

        case ModbusVFD::STOP:
            _operation = _operation & ~MBE_OPERATE;
            cmd->_pendingValue = ModValue(_operation);

            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_WR_U16T, MBE_WR_CMD, ModValue(_operation));
            break;

        case ModbusVFD::SETSPEED:
            if (Constants::VFD_maxFreq(Config::id()) < value) // clip
              value = Constants::VFD_maxFreq(Config::id());
	          _speed = value;
	   
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                ModbusVFD::MB_WR_U16T, MBE_WR_SPEED, ModValue(_speed));
            break;
        case ModbusVFD::WRITE:
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_WR_U16T, cmd->_pendingRegister, cmd->_pendingValue);
            break;
        case ModbusVFD::GETSPEED:
        case ModbusVFD::GETDIRECTION:
        case ModbusVFD::STATUS:
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_RD_U16T, MBE_RD_STATUS, ModValue(MBE_RD_STATCOUNT));
	    wr = false;
            break;
        case ModbusVFD::READ:   // all gs1 reads are u16 
            _lastPacketLength = constructTxMsg(_lastPacket,  sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_RD_U16T, cmd->_pendingRegister, ModValue(1) );
	    wr = false;
            break;
	      default:
      	    break;
    }

    _lastAckErrLength = 5;
    _lastAckCode = ModbusVFD::MSG_WAITING;   
    if (wr) {  //write register pattern
      _lastAckExpLength = ModbusVFD::MB_WR_U16T_RESPLEN;
    } else {   //read register pattern
      _lastAckExpLength = ModbusVFD::MB_RD_U16T_RESPLEN;
    }
    return ModbusVFD::SUCCESS;
}


ModbusVFD::MessageRet ModBlowerEaton::checkResult(const uint8_t * ack, int acklen ) 
{
bool devok = true;

  if (acklen > 0) // check leading char
  {
    if (ack[0] != _mbAddr) // unexpected echo
      return ModbusVFD::MSG_COMMERROR;   // force a resync.
  }
  present(true);
  
  if (acklen > 1)  // check function code
  {
    if ((ack[1]&0x7f) != _lastPacket[1]) // unexpected echo of function code
      return ModbusVFD::MSG_COMMERROR;   // force a resync.
    if (ack[1] & 0x80) // bit set for error
      devok = false;
  }
  
  if (devok && (acklen == _lastAckExpLength))
  {
	  // check CRC
    return ModbusVFD::MSG_OK;
  }

  if ((!devok) && (acklen == _lastAckErrLength))
    return ModbusVFD::MSG_DEVERROR;

  return ModbusVFD::MSG_WAITING;
}


void ModBlowerEaton::receiveComplete(ModbusVFD::MessageRet rcode)
{
  if (ModbusVFD::STATUS == _lastCmdIndex) {
    present(rcode == ModbusVFD::MSG_OK);
    switch (rcode) {
      case ModbusVFD::MSG_OK:        /*g_sysMon->printf("VFD_MB: OK");*/ break;                     
      case ModbusVFD::MSG_COMMERROR: g_sysMon->printf("VFD_MB: COMM ERROR"); break;
      case ModbusVFD::MSG_TIMEOUT:   g_sysMon->printf("VFD_MB: COMM TIMEOUT"); break; 
      case ModbusVFD::MSG_WAITING:   g_sysMon->printf("VFD_MB: UNEXPECTEDLY STILL WAITING"); break; 
      case ModbusVFD::MSG_DEVERROR:  g_sysMon->printf("VFD_MB: DEVICE ERROR"); break; 
      default:                       g_sysMon->printf("VFD_MB: UNEXPECTED RESULT");  present(true); break; 
    }
  }
}


int ModBlowerEaton::initialize() 
{
  clearRegisterLines();
 // init group
  // Can't do this on Eaton, apparently the underlying code is GS1 only!!!
#if 0
  addRegisterLine(   132, ModValue( 10), true);      // max-T decel
  addRegisterLine(     1, ModValue( 60), true);      // Hz f-max
  addRegisterLine(     2, ModValue(  0), true);      // Hz f-min
  addRegisterLine(     3, ModValue(  5), true);      // max T acc.
  addRegisterLine(     4, ModValue( 10), true);      // max-T decel
  addRegisterLine(     5, ModValue(  1), true);      // coast to stop
  addRegisterLine(     6, ModValue(  0), true);      // energy optimizer
  addRegisterLine(     7, ModValue(230), true);      // motor nom voltage.
  addRegisterLine(     8, ModValue( 70), true);      // amps
  addRegisterLine(     9, ModValue( 60), true);      // freq
  addRegisterLine(    11, ModValue( 30), true);     // 
  addRegisterLine(    12, ModValue(  3), true);      // modbux control
  addRegisterLine(    14, ModValue(101), true);      // password
#endif
  return 0;
}


int ModBlowerEaton::selftest() { return 0;}


bool ModBlowerEaton::isRunning()
{
  if (_operation != 0) {
    return (true);
  }
  return (false);
}
