// ---------------------------------------------------------------------------
// Modbus Watlow.cpp
//    
// Created: 9/27/2019
//
// Notes:
//
// ---------------------------------------------------------------------------

#include <stdio.h>
#include "constants.h"
#include "mbComms.h"
#include "ModWatlow.h"
//                            reg, type, uint, float

ModWatlow::ModWatlow(int numChannels) :
  _numChannels(numChannels),
  _errorState(0),
  _name("Watlow")
{
  _observer = NULL;
  _requestor = NULL;
}


ModbusVFD::RValue ModWatlow::startCommand( ModCommand * cmd )
{
    bool vTypeF32 = (cmd->_pendingValue.getType() == ModValue::MV_F32T);  //  op type is determined by pendingValue

    _lastCmdIndex = cmd->_cmdIndex;
    _lastAckCode = ModbusVFD::MSG_WAITING;   
    _lastAckErrLength = 5;

    switch( _lastCmdIndex ){
#if 0
      case ModbusVFD::CLEAR_LIMIT:
            value = cmd->_pendingValue.getUInt16T();
            if (WL_A == Value)
              _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                    MB_WR_U16T, MBWAT_WR_CLRLIMIT_A_REG, 0);
            else
              _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                    MB_WR_U16T, MBWAT_WR_CLRLIMIT_B_REG, 0);
            _lastAckExpLength = ModbusVFD::MB_WR_U16T_RESPLEN;
            break;
#endif
      case ModbusVFD::WRITE:
            if (vTypeF32) 
            {
              _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                    ModbusVFD::MB_WR_F32T, cmd->_pendingRegister, cmd->_pendingValue);
              _lastAckExpLength = ModbusVFD::MB_WR_F32T_RESPLEN;
            }
            else 
            {
              _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                    ModbusVFD::MB_WR_U16T, cmd->_pendingRegister, cmd->_pendingValue);
              _lastAckExpLength = ModbusVFD::MB_WR_U16T_RESPLEN;
            }
            break;
        case ModbusVFD::READ:
            if (vTypeF32) 
            {
              _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                   ModbusVFD::MB_RD_F32T, cmd->_pendingRegister, ModValue(2));
              _lastAckExpLength = ModbusVFD::MB_RD_F32T_RESPLEN;
            }
            else
            {
              _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                   ModbusVFD::MB_RD_U16T, cmd->_pendingRegister, ModValue(1));
              _lastAckExpLength = ModbusVFD::MB_RD_U16T_RESPLEN;
            }
            break;
	      default:
	    break;
    }

    return ModbusVFD::SUCCESS;
}


ModbusVFD::MessageRet ModWatlow::checkResult(const uint8_t * ack, int acklen ) 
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

int ModWatlow::initialize(/*mbComms * mb, ModbusVFD::DevSelect node*/) 
{ 
  int rcode = -3;
  clearRegisterLines();
//  addRegisterLine(                     282, ModValue(1331),           true);     //  Set Word Order, just to make sure
  addRegisterLine(                     370, ModValue(48),             true);     //  Probe A is K-Type
  addRegisterLine(                     394, ModValue((float)MBWAT_TEMP_MAX_A), true);        //             1050 Max
  addRegisterLine(                     726, ModValue((float)MBWAT_TEMP_LIMIT_A), true);     //             1050 Limit
  addRegisterLine(                     460, ModValue(48),             true);     //  Probe B is K-Type
  addRegisterLine(                     484, ModValue((float)MBWAT_TEMP_MAX_B ),   true);     //              675 Max
  addRegisterLine(                     756, ModValue((float)MBWAT_TEMP_LIMIT_B ),   true);   //              675 Limit
  addRegisterLine( MBWAT_WR_CLRLIMIT_A_REG, ModValue(0),              true, true);     //  Clear A Fault, in case it's latched at startup 
  addRegisterLine( MBWAT_WR_CLRLIMIT_B_REG, ModValue(0),              true, true);     //  Clear B Fault
  addRegisterLine( MBWAT_RD_TEMP_A_HTR_REG, ModValue((float) 0.0),    false);    //  Set ReadTemp A to be a Float, false says don't initialize
  rcode = addRegisterLine( MBWAT_RD_TEMP_B_HTR_REG, ModValue((float) 0.0),   false);    //      ReadTemp B

  return rcode;
}


int ModWatlow::selftest() 
{ 
   return 0;
}

bool ModWatlow::isRunning()
{
  return (true);
}
