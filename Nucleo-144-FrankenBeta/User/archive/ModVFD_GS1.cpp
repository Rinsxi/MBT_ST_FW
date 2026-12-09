// ---------------------------------------------------------------------------
// Modbus GS1 VFD.cpp
//    
// Created: 8/12/2019
//
// Specialization Class for use of Automation Direct GS1 VFD
//
// Notes:
//   - Error handling is only partially implemented, still more than before.
//   - Using the VFD on the Blower is differerent than using on the Agitator.
//   - Speed on the blower is specified as Hz, 
//   - Speed on the agitator is specified in tenths of normal range (i.e. 1000 = Normal Speed)   
//
// ---------------------------------------------------------------------------

#include <stdio.h>
#include "constants.h"
#include "errorHandler.h"
#include "mbComms.h"
#include "ModVFD_GS1.h"
#include "systemMonitor.h"

extern ErrorHandler* g_errorHandler;

uint16_t ModVFD_GS1::MBGS1_MAINBLOWER_FORWARD;
uint16_t ModVFD_GS1::MBGS1_MAINBLOWER_REVERSE;
uint16_t ModVFD_GS1::MBGS1_DRUMAGITATOR_FORWARD;
uint16_t ModVFD_GS1::MBGS1_DRUMAGITATOR_REVERSE;

ModVFD_GS1::ModVFD_GS1(ModbusVFD::DevSelect dev) :
  _operation(0),
  _setSpeed(0),
  _type(dev)
  {

    if( Constants::reverseGS1MainBlowerDirection(Config::id()) ){
      MBGS1_MAINBLOWER_FORWARD = 0x01;
      MBGS1_MAINBLOWER_REVERSE = 0x00;
    }else{
      MBGS1_MAINBLOWER_FORWARD = 0x00;
      MBGS1_MAINBLOWER_REVERSE = 0x01;
    }
    if( Constants::reverseGS1DrumAgitatorDirection(Config::id()) ){
      MBGS1_DRUMAGITATOR_FORWARD = 0x01;
      MBGS1_DRUMAGITATOR_REVERSE = 0x00;
    }else{
      MBGS1_DRUMAGITATOR_FORWARD = 0x00;
      MBGS1_DRUMAGITATOR_REVERSE = 0x01;
    }

    switch(_type) {
      default:  //glog config error here
      case ModbusVFD::MAIN_BLOWER:  _mbAddr = ModbusVFD::NODE_MAINBLOWERGS1; 
            _fwdCmd = MBGS1_MAINBLOWER_FORWARD;
            _revCmd = MBGS1_MAINBLOWER_REVERSE;
            _maxSpeed = Constants::VFD_maxFreq(Config::id());
            _fullSpeed  = Constants::VFD_fullFreq(Config::id());
            _minSpeed = 0;                            //todo, We should find the correct value.
            _name = "Blower GS1 VFD";
            break;
      case ModbusVFD::DRUM_AGITATOR: _mbAddr = ModbusVFD::NODE_DRUMAGITATORGS1;
            _fwdCmd = MBGS1_DRUMAGITATOR_FORWARD;
            _revCmd = MBGS1_DRUMAGITATOR_REVERSE;
            _maxSpeed = Constants::drumAgitatorSpeedLimit(Config::id());    // speed limit in arbitrary units.
            _fullSpeed = Constants::drumAgitatorSpeedRatio_Hz(Config::id(), DRUM_FULL_SPEED_HZ);  // scaling factor applied before limit
            _minSpeed = Constants::drumAgitatorSpeedRatio_Hz( Config::id(), DRUM_MIN_HZ);
            _name = "Drum GS1 VFD";
            break;
    }

    _direction = _fwdCmd;
    _observer = NULL;
    _requestor = NULL;
  }




ModbusVFD::RValue ModVFD_GS1::startCommand( ModCommand * cmd )
{
    bool wr = true;
    uint16_t value = cmd->_pendingValue.getUInt16();
    int val;
    _lastCmdIndex = cmd->_cmdIndex;   
    switch( _lastCmdIndex ){
    case ModbusVFD::START:
            _lastRegister = MBGS1_WR_CMDREG;
            _operation = _operation | MBGS1_OPERATE;

            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                    ModbusVFD::MB_WR_U16T, _lastRegister , ModValue(_operation));
            break;

        case ModbusVFD::STOP:
            _lastRegister = MBGS1_WR_CMDREG;
            _operation = _operation & ~MBGS1_OPERATE;

            _lastPacketLength = constructTxMsg(_lastPacket,sizeof(_lastPacket),  _mbAddr,
                     ModbusVFD::MB_WR_U16T, _lastRegister, ModValue(_operation));
            break;

        case ModbusVFD::FORWARD:
            _lastRegister = MBGS1_WR_DIRREG;
            _direction = _fwdCmd;
            _lastPacketLength = constructTxMsg(_lastPacket,sizeof(_lastPacket),  _mbAddr,
                     ModbusVFD::MB_WR_U16T, _lastRegister, ModValue(_direction));
            break;

        case ModbusVFD::REVERSE:
            _lastRegister = MBGS1_WR_DIRREG;
            _direction = _revCmd;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                     ModbusVFD::MB_WR_U16T, _lastRegister, ModValue(_direction));
            break;

        case ModbusVFD::SETSPEED:
            _lastRegister = MBGS1_WR_SPEEDREG;
            val = int (value);
            val *=  _fullSpeed;
	          val  /=  _maxSpeed;
	          if (_fullSpeed < val){ // clip
                    val = _fullSpeed;
                  }

	          //Allow 0hz. CLI uses 0 to stop the motor
            if( (val != 0 ) && (val < _minSpeed) ){
              val = _minSpeed;
	          }

	          _setSpeed = uint16_t(val);
 
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                     ModbusVFD::MB_WR_U16T, _lastRegister, ModValue(_setSpeed));  // speed is in 1/10ths of Hz
            break;
        case ModbusVFD::WRITE:
            _lastRegister = cmd->_pendingRegister;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                     ModbusVFD::MB_WR_U16T, _lastRegister, cmd->_pendingValue);
            break;
        case ModbusVFD::STATUS2:
            _lastRegister = MBGS1_RD_STATUS2REG;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_RD_U16T, _lastRegister, ModValue(MBGS1_RD_STATCOUNT));
              wr = false;
            break;
        case ModbusVFD::STATUS:
            _lastRegister = MBGS1_RD_STATUS1REG;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_RD_U16T, _lastRegister, ModValue(MBGS1_RD_STATCOUNT));
              wr = false;
            break;
       case ModbusVFD::GETSPEED:
            _lastRegister = MBGS1_RD_SPEEDREG;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_RD_U16T, _lastRegister, ModValue(MBGS1_RD_STATCOUNT));
              wr = false;
            break;
       case ModbusVFD::GETCURRENT:
            _lastRegister = MBGS1_RD_CURRENT;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_RD_U16T, _lastRegister, ModValue(MBGS1_RD_STATCOUNT));
                 wr = false;
            break;
       case ModbusVFD::GETRPM:
            _lastRegister = MBGS1_RD_RPM;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_RD_U16T, _lastRegister, ModValue(MBGS1_RD_STATCOUNT));
                 wr = false;
            break;
        case ModbusVFD::GETDIRECTION:
            _lastRegister = MBGS1_RD_STATUS2REG;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_RD_U16T, _lastRegister, ModValue(MBGS1_RD_STATCOUNT));
              wr = false;
            break;
        case ModbusVFD::READ:
            _lastRegister = cmd->_pendingRegister;
            _lastPacketLength = constructTxMsg(_lastPacket, sizeof(_lastPacket), _mbAddr,
                 ModbusVFD::MB_RD_U16T, _lastRegister, ModValue(1));
             wr = false;
            break;
        default:
            break;
    }

    _lastPacketLength = MBGS1_TXMSG_LEN;
    _lastAckCode = ModbusVFD::MSG_WAITING;   
    if (wr) {  //write register pattern
      _lastAckErrLength = 5;
      _lastAckExpLength = MBGS1_WR_RESPLEN;
    } else {   //read register pattern
      _lastAckErrLength = 5;
      _lastAckExpLength = MBGS1_RD_RESPLEN;
    }
    return ModbusVFD::SUCCESS;
}

bool ModVFD_GS1::getHz(int &hertz) {
  bool fresh = !_staleSpeed;

  hertz = _readSpeed;
  _staleSpeed = true;
  return fresh;
}


//-------------------------------------------------------------------
// Return current in A
//
int  ModVFD_GS1::getSetSpeed()
{
  int setSpeed = _setSpeed;
  if(_type == ModbusVFD::MAIN_BLOWER){
    setSpeed = Constants::mainBlowerSetSpeed_Hz(Config::id(), _setSpeed);
  }

  return setSpeed;
}

//-------------------------------------------------------------------
// Return current in A
//
bool ModVFD_GS1::getCurrent(float &current)
{
  bool fresh = !_staleCurrent;
  current = ((float)_readCurrent)/10;
  _staleCurrent = true;
  return fresh;
}

//-------------------------------------------------------------------
// Return RPM
//
bool ModVFD_GS1::getRPM(float &rpm)
{
  bool fresh = !_staleRPM;
  if( _type == ModbusVFD::DRUM_AGITATOR ){
    //return agitator's RPM and not the motor
    rpm = ((float)_readRPM)/DRUM_MOTOR_TO_AGITATOR_GEAR_RATIO;
  }else{
    rpm = ((float)_readRPM);
  }
  _staleRPM = true;
  return fresh;
}


//-------------------------------------------------------------------
// Return freq from RPM
//
bool ModVFD_GS1::getFreqFromRPM(int &hz)
{
  if( _type == ModbusVFD::MAIN_BLOWER ){
    float hzFloat = Constants::mainBlowerFreqFromRpm_Hz(Config::id(), _readRPM, MAIN_BASE_FREQ, MAIN_TARGET_RPM);
    hz = (int)hzFloat;
  }else{
    hz = 0; //Not supported for now
  }
  return true;
}

void
ModVFD_GS1::setMaximumSpeed(int const val){
  if(_type == ModbusVFD::MAIN_BLOWER){
    _maxSpeed = _fullSpeed = val;
  };
};


//----------------------------------------
bool ModVFD_GS1::getStatus1(uint32_t &status)
{
  bool fresh = !_stale1;
  status = _status1;

  _stale1 = true;
  return fresh;
}

//----------------------------------------
//In q-series direction of the motor is reversed.
//Take this into account when return the actual direction.
bool ModVFD_GS1::getDir(int &norm) {
  bool fresh = !_stale2;
  uint32_t regFwdValue = 0;
  uint32_t regRevValue = 3;
  uint32_t currentDir = (_status2 & MBGS1_STAT2_DIRMASK) >> MBGS1_STAT2_DIRSHIFT;

  if ( ((_type == ModbusVFD::MAIN_BLOWER) &&   Constants::reverseGS1MainBlowerDirection(Config::id()))
        ||
       ((_type == ModbusVFD::DRUM_AGITATOR) && Constants::reverseGS1DrumAgitatorDirection(Config::id())) )
  {
    regFwdValue = 3;
    regRevValue = 0;
  }

  if( currentDir == regFwdValue )
  {
    norm = ModbusVFD::FORWARD;
  }
  else if ( currentDir == regRevValue )
  {
    norm = ModbusVFD::REVERSE;
  }
  else
  {
    norm = ModbusVFD::UNKNOWN;  //Transition ( 1 or 2 ) or bad state
  }

  _stale2 = true;
  return fresh;
}


ModbusVFD::MessageRet ModVFD_GS1::checkResult(const uint8_t * ack, int acklen ) 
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
  {
    return ModbusVFD::MSG_DEVERROR;
  }
  return ModbusVFD::MSG_WAITING;
}

void ModVFD_GS1::receiveComplete(ModbusVFD::MessageRet rcode)
{
  switch (_lastCmdIndex) {
    case ModbusVFD::STATUS:       _status1 =   _lastValue.getUInt16(); _stale1 = false;
                                  present(rcode == ModbusVFD::MSG_OK);    
                                break;
    //TODO status2 should not read _readSpeed. It works because we never pull status2.
    //status2 gets pulled when we pull GETDIRECTION. We should get rid of GETDIRECTION and use
    //status2 name
    case ModbusVFD::STATUS2:
    case ModbusVFD::GETSPEED:     _readSpeed = _lastValue.getUInt16(); _staleSpeed = false; break; 
    case ModbusVFD::GETDIRECTION: _status2 =   _lastValue.getUInt16(); _stale2 = false;     break;
    case ModbusVFD::GETRPM:       _readRPM =   _lastValue.getUInt16(); _staleRPM = false;     break;
    case ModbusVFD::GETCURRENT:   _readCurrent =  _lastValue.getUInt16(); _staleCurrent = false;     break;
    default:
      break;
  }

  //-------------
  if( Constants::gs1VerboseMessages(Config::id()) )
  {
    switch (rcode) {
      case ModbusVFD::MSG_OK:        /*g_sysMon->printf("VFD_MB: OK");*/ break;                     
      case ModbusVFD::MSG_COMMERROR: g_sysMon->printf("VFD_MB: COMM ERROR"); break;
      case ModbusVFD::MSG_TIMEOUT:   if( Constants::gs1VerboseMessages(Config::id()) )
                                   {
                                     g_sysMon->printf("VFD_MB: COMM TIMEOUT"); 
                                   }
      case ModbusVFD::MSG_WAITING:   g_sysMon->printf("VFD_MB: UNEXPECTEDLY STILL WAITING"); break; 
      case ModbusVFD::MSG_DEVERROR:  g_sysMon->printf("VFD_MB: DEVICE ERROR"); break; 
      default:                       g_sysMon->printf("VFD_MB: UNEXPECTED RESULT");  present(true); break; 
    }
  }
}

int ModVFD_GS1::initialize(/*mbComms * mb, ModbusVFD::DevSelect node*/) 
{
  int rcode = -3;

    clearRegisterLines();

    switch(_type) {
      case ModbusVFD::MAIN_BLOWER:   
           addRegisterLine( 0x91e, ModValue(1), true, true);      // clear any comms errors
           addRegisterLine(     0, ModValue(230), true);                      // motor nominal v
           addRegisterLine(     1, ModValue(36), true);                        // NOMINAL Amps
           addRegisterLine( 0x003, ModValue(MAIN_TARGET_RPM), true);            // base RPM
           addRegisterLine( 0x004, ModValue(MAIN_MAX_RPM), true);               // max RPM 
           addRegisterLine( 0x100, ModValue(0), true);                        // ramp to stop
           addRegisterLine( 0x101, ModValue(60), true);                       // T acc
           addRegisterLine( 0x102, ModValue(Constants::mainBlowerDecelTimex10(Config::id())), true); // T dec
           addRegisterLine( 0x300, ModValue(3), true);                        // Op Sourced RS485
           addRegisterLine( 0x400, ModValue(5), true);                        // Freq Sourced RS485
           addRegisterLine( 0x900, ModValue(ModbusVFD::NODE_MAINBLOWERGS1), true);
           addRegisterLine( 0x901, ModValue(1), true);                        // 9600 
           addRegisterLine( 0x902, ModValue(3), true);                        // RTU,8,N,2 
           addRegisterLine( 0x903, ModValue(2), true);                        // Coast to stop on xmit errors 
           rcode = addRegisterLine(MBGS1_WR_DIRREG, ModValue(MBGS1_MAINBLOWER_FORWARD), true);
           break;

      case ModbusVFD::DRUM_AGITATOR:
           //PS: We are not setting the base freq (P0.02), because default is 60hz and that's what we want anyway.
           addRegisterLine( 0x91e, ModValue(1), true, true);      // clear any comms errors
           addRegisterLine(     0, ModValue(230), true);    // motor nominal v
           addRegisterLine(     1, ModValue(DRUM_TARGET_A), true);    //NOMINAL Amps
           addRegisterLine( 0x003, ModValue(DRUM_TARGET_RPM), true);     // base RPM
           addRegisterLine( 0x004, ModValue(DRUM_MAX_RPM), true);     // max RPM
           addRegisterLine( 0x100, ModValue(1), true);     // coast to stop
           addRegisterLine( 0x101, ModValue(20), true);     // T acc
           addRegisterLine( 0x102, ModValue(20), true);     // T dec
           addRegisterLine( 0x300, ModValue(3), true);     // Op Sourced RS485
           addRegisterLine( 0x302, ModValue(1), Constants::DrumAgitatorThermostat(Config::id()));      // Normally Closed Thermostat = true
           addRegisterLine( 0x400, ModValue(5), true);     // Freq Sourced RS485
           addRegisterLine( 0x900, ModValue(ModbusVFD::NODE_DRUMAGITATORGS1), true);    
           addRegisterLine( 0x901, ModValue(1), true);    // 9600 
           addRegisterLine( 0x902, ModValue(3), true);   // RTU,8,N,2
           addRegisterLine( 0x903, ModValue(2), true);   // Coast to stop on xmit errors
           rcode =
             addRegisterLine(MBGS1_WR_DIRREG, ModValue(MBGS1_DRUMAGITATOR_FORWARD), true);
           break;

      default:                            
           g_errorHandler->registerError(ErrorHandler::INVALID_OPTION_IN_SWITCH_STMT,
                                             __FILE__, __LINE__);
           break;
    }
    return rcode;
}


int ModVFD_GS1::selftest() { 

   return 0;
}

