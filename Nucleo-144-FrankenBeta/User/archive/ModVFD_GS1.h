// ---------------------------------------------------------------------------
// ModVFD_GS1.h
//    
// Description: GS1 VFD Specific controls for modbus RTU.
//
// Created: 9/27/2016
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "comms.h"
#include "constants.h"
#include "modbusVFD.h"
#include "ModDevice.h"

class ModVFD_GS1 : public ModDevice {
public:

  ModVFD_GS1(ModbusVFD::DevSelect);
  ~ModVFD_GS1() {};

  ModbusVFD::RValue     startCommand( ModCommand * );
  ModbusVFD::MessageRet checkResult( const uint8_t *, int );
  void                  receiveComplete(ModbusVFD::MessageRet);
  int 			            initialize();
  int			              selftest();
  ModbusVFD::RegType    getRegType( uint16_t );
  int                   getConfigReg( uint16_t );
  ModValue              getConfigVal( uint16_t ); 
    
  bool                  isNull()    { return false; };
  bool                  isRunning() { return (_operation); };
  int                   getSetSpeed();
  char *                name()      { return(NULL == _name?const_cast<char*>("Bad GS1 VFD"):_name); };
  bool                  getHz(int &hertz);
  bool                  getDir(int &norm);
  bool                  getCurrent(float &current);
  bool                  getRPM(float &rpm);
  bool                  getFreqFromRPM(int &hz);
  bool                  getStatus1(uint32_t &status);

  void                  setMaximumSpeed(int const val);

  static float drumAgitatorExpectedRPM(Config::MODEL const id, uint32_t speedPrecentx10)
  {
  switch(Config::seriesFromID(id))
    case Config::PR:
    case Config::R:

    case Config::Q:
    case Config::PQ:
    default:
    {
      // Agitator RPM = ((DRUM_BASE_SPEED_HZ * (freq / DRUM_BASE_SPEED_HZ) ) / DRUM_MOTOR_TO_AGITATOR_GEAR_RATIO)
      float motorRPM = (( (speedPrecentx10 * DRUM_FULL_SPEED_HZ) /1000) * DRUM_TARGET_RPM) / DRUM_BASE_SPEED_HZ;
      return (motorRPM/DRUM_MOTOR_TO_AGITATOR_GEAR_RATIO);
    }
  };


private:
  // components
  uint16_t       _operation;
  uint16_t       _direction;
  int            _setSpeed;
  uint8_t        _mbAddr = ModbusVFD::NODE_NONE;
  ModbusVFD::DevSelect _type;
  uint16_t       _fwdCmd;
  uint16_t   	   _revCmd;
  uint16_t       _fullSpeed;
  uint16_t   	   _maxSpeed;
  uint16_t       _minSpeed;
  char *         _name;
  uint16_t       _status1 = 0;
  uint16_t       _status2 = 0;
  uint16_t       _readSpeed =0;
  uint16_t       _readRPM = 0;
  uint16_t       _readCurrent = 0;
  bool           _stale1 = true;
  bool           _stale2 = true;
  bool           _staleSpeed = true;
  bool           _staleCurrent = true;
  bool           _staleRPM = true;

  // -- constants
  static const uint8_t MB_READFUNC = 3;
    static const uint16_t MBGS1_RD_STATUS1REG = 0x2100;
    static const uint16_t MBGS1_RD_STATUS2REG = 0x2101;
      static const uint16_t MBGS1_STAT2_DIRSHIFT = 3;
      static const uint16_t MBGS1_STAT2_DIRMASK = (0x3<<MBGS1_STAT2_DIRSHIFT);
    static const uint16_t MBGS1_RD_SPEEDREG   = 0x2103;
      static const uint8_t MBGS1_RD_STATCOUNT = 1;
  static const uint16_t MBGS1_RD_CURRENT = 0x2104;
  static const uint16_t MBGS1_RD_RPM = 0x2107;

  static const uint8_t MB_WRITEFUNC = 6;
    static const uint16_t MBGS1_WR_SPEEDREG = 0x91a; // P9.26
    static const uint16_t MBGS1_WR_CMDREG = 0x91b;   //P9.27
      static const uint16_t MBGS1_OPERATE = 0x01;
    static const uint16_t MBGS1_WR_DIRREG = 0x91c;   // P9.28
      static uint16_t MBGS1_MAINBLOWER_FORWARD;
      static uint16_t MBGS1_MAINBLOWER_REVERSE;
      static uint16_t MBGS1_DRUMAGITATOR_FORWARD;
      static uint16_t MBGS1_DRUMAGITATOR_REVERSE;

  static const uint8_t MBGS1_TXMSG_LEN = 8;
  static const uint8_t MBGS1_RD_RESPLEN = 7;
  static const uint8_t MBGS1_WR_RESPLEN = 8;
  
  static const int MAIN_BASE_FREQ = 600;
  static const int MAIN_TARGET_RPM = 3470;          //was 1750;
  static const int MAIN_MAX_RPM = MAIN_TARGET_RPM;  //was 2250;

  static const int DRUM_MOTOR_TO_AGITATOR_GEAR_RATIO = 30;
  static const int DRUM_BASE_SPEED_HZ = 600;                                          //Base freq is 60hz
  static const int DRUM_FULL_SPEED_HZ = 650;                                          //Full speed freq. in 1/10th hz ( 65 HZ )
  static const int DRUM_TARGET_RPM = (57 * DRUM_MOTOR_TO_AGITATOR_GEAR_RATIO );       //shaft turns at 57 RPM at 60 Hz and the gear ratio is 30:1 (57*30)
  static const int DRUM_MAX_RPM = (77 * DRUM_MOTOR_TO_AGITATOR_GEAR_RATIO);           //Max output RPM is 77 (77*30)
  static const int DRUM_MIN_RPM = ((59 * DRUM_MOTOR_TO_AGITATOR_GEAR_RATIO) / 10);    //Min output RPM is 5.9(5.9*30)
  static const int DRUM_MIN_HZ = (((DRUM_MIN_RPM * 60 * 10)/DRUM_TARGET_RPM) );       //Min allowed freq. in 1/10th hz ( 6.2 hz )

  const int DRUM_TARGET_A = Constants::drumAgitatorFullCurrentA(Config::id());

  };
