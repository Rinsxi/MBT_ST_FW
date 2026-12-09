#include "log.h"
#include "mbComms.h"
#include "modbusVFD.h"
#include "ModWatlow.h"
#include "watlowLimiter.h"
#include "systemMonitor.h"


WatlowLimiter::WatlowLimiter(mbComms * mb, ModbusVFD::DevSelect node, int num)
{ 
  _mb = mb;
  _node = node;
  _numChannels = num;
  for (int i=0; i< WL_MAXCHAN; i++) 
  {
    WatlowLimiter::_channelTemp[i] = -1;
    WatlowLimiter::_channelSafe[i] = 0;
  }
}

ModbusVFD::DevSelect WatlowLimiter::_node;
int                  WatlowLimiter::_numChannels;
mbComms *            WatlowLimiter::_mb;
int                  WatlowLimiter::_pollCounter;
float                WatlowLimiter::_channelTemp[WL_MAXCHAN];    // Channel A = Main Air Heater
uint16_t             WatlowLimiter::_channelSafe[WL_MAXCHAN];

void WatlowLimiter::resultHandler(void *parameter)
{
  uint16_t lastReg;
  ModbusVFD::Command lastCommand;
  WL_CHANNEL doASTchannel = WL_NONE;

  WatlowLimiter *pWatlowLimiter = static_cast<WatlowLimiter *> (parameter);

  if (_numChannels > 0)
  {
    _mb->getLastCommand(_node, &lastCommand, &lastReg);
    {
      if (ModbusVFD::READ == lastCommand)
      {
        switch(lastReg) {
          case ModWatlow::MBWAT_RD_LIMIT_A_HTR_REG: _channelSafe[WL_A] = _mb->getValueU16T(_node);  doASTchannel = WL_A ; break;
          case ModWatlow::MBWAT_RD_LIMIT_B_HTR_REG: _channelSafe[WL_B] = _mb->getValueU16T(_node);  doASTchannel = WL_B; break;
          case ModWatlow::MBWAT_RD_TEMP_A_HTR_REG:  _channelTemp[WL_A]  = _mb->getValueF32T(_node); doASTchannel = WL_A; break;
          case ModWatlow::MBWAT_RD_TEMP_B_HTR_REG:  _channelTemp[WL_B]  = _mb->getValueF32T(_node); doASTchannel = WL_B; break;
          default: break; // ignore anything else
        }
        if( doASTchannel != WL_NONE )
        {
          pWatlowLimiter->selfTest(doASTchannel, MsgType::AST);
        }
      }
    }
  }
}


bool WatlowLimiter::pollRequest()    // returns true if the full suite had been sent.
{
  if (_numChannels > 0)
  {
    _pollCounter++;
    switch (_pollCounter) {
      default: _pollCounter=0;
      case 0: _mb->queueRead(_node, ModWatlow::MBWAT_RD_LIMIT_A_HTR_REG); break;
      case 1: _mb->queueRead(_node, ModWatlow::MBWAT_RD_LIMIT_B_HTR_REG); break;
      case 2: _mb->queueRead(_node, ModWatlow::MBWAT_RD_TEMP_A_HTR_REG); break;
      case 3: _mb->queueRead(_node, ModWatlow::MBWAT_RD_TEMP_B_HTR_REG);
              return true;
              break;
        }
    return false;
  }
  return true;
}


WatlowLimiter::WL_STATE WatlowLimiter::safe(WL_CHANNEL chan) {
  if ( _channelTemp[chan] > TC_NC_ERROR_READING ) {  // tc is unplugged
    return WatlowLimiter::WL_ERROR;  
  }
  else if ( _channelTemp[chan] == -1 ) { // first few readings are -1...stay in nrdy
    return WatlowLimiter::WL_NRDY; 
  }
  else if ( _channelSafe[chan] == 0 ) { // safe reading is still at inital value.
   return WatlowLimiter::WL_NRDY;  
  }
  else if ( ModWatlow::MBWAT_RD_LIMIT_SAFE == _channelSafe[chan] ) { // finally received the safe reading from wastlow, ready to use
    return WatlowLimiter::WL_OK;
  }
  else {
    return WatlowLimiter::WL_ERROR; 
  }
}


WatlowLimiter::WL_STATE WatlowLimiter::getTemp(WL_CHANNEL chan, float * temp) {
  *temp = _channelTemp[chan]; 
  return safe(chan);
}

//-------------------------------------------
// Selftest to check the temperature on a given channel.

WatlowLimiter::WL_STATE WatlowLimiter::selfTest(WL_CHANNEL chan, MsgType const msgType, char *errorMsgBuffer, int bufferLen )
{
  float temp = _channelTemp[chan];
  WL_STATE status = WL_OK;
  EventID eventId;

  float tripTemp = (chan == WL_A) ? ModWatlow::MBWAT_TEMP_LIMIT_A : ModWatlow::MBWAT_TEMP_LIMIT_B;

  if( (status = safe(chan)) != WL_OK )
  {
    if( bufferLen )
    {
      snprintf( errorMsgBuffer, bufferLen, "Bad status=%u chan=%u", status, chan);
    }
    eventId = (chan == WL_A) ? EventID::watlowSafe_A : EventID::watlowSafe_B;
    g_sysMon->event( msgType, eventId, SysMonResult::Fail, status );
  }
  else if( (temp < 32) || (temp > tripTemp) )
  {
    if( bufferLen )
    {
      snprintf( errorMsgBuffer, bufferLen, "Bad Temp=%4.1f chan=%u", temp, chan);
    }
    eventId = (chan == WL_A) ? EventID::watlowTC_A : EventID::watlowTC_B;
    g_sysMon->event( msgType, eventId, SysMonResult::Fail, temp );
    status = WL_ERROR;
  }
  return status;
}


void WatlowLimiter::report() {
  float aux_temp, air_temp;

  getTemp(WL_AIR, &air_temp);
  getTemp(WL_AUX, &aux_temp);

  g_sysMon->printf("Watlow:Main %5.2f %s     Aux %5.2f, %s\r",
                             air_temp, (safe(WL_AIR)?"-":"OVERLIMIT"),
                             aux_temp, (safe(WL_AUX)?"-":"OVERLIMIT"));
}
