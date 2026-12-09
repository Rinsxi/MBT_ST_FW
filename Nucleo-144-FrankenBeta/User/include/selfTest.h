// ---------------------------------------------------------------------------
// selfTest.h
//    
// Description: self test class. Used by POST, BIST and AST
//
//  Copyright 2021 Bellwether Coffee
//  Author:   Payman Dadashpour
//
// Created: 20-Jan-2021
// ---------------------------------------------------------------------------
#pragma once

class Kiosk;

#include "beanGate.h"

enum class Tests {
   FirstTest = 0,
   DigitalOutput = FirstTest,  //post only
   ModbusComm,                 //post only

   BoardRev,
   TC,
   WatlowTC_unused,   // retired; slot kept -- Tests ordinals are bit
                      // positions in GetTestConditions' reported word
   BeanLoad,
   BeanDropOpen,
   BeanDropClosed,
   BeanExit,
   DrumAgitatorVFD, //TODO: this is unused we need to remove it later
   MainBlower,
   Bypass,
   BeanCooling,

   NumTests,
   FirstBIST = BoardRev,
   LastBIST = NumTests - 1,
 };

class SelfTest
{
public:

  enum State{
    StateStartTest = 0,
    StatePostError,
    StatePending,
    StateClearPostError,
  };

  enum StateMotor{
    StateMotorTest1 = 0,
    StateMotorTest2,
    StateMotorTest3
  };

  enum StateBeanSensor{
     StateOpen = 0,
     StateWait,
     StateClose
   };

  enum Status{
    Passed =0,
    Failed,
    Pending,
  };

  enum PostType{
    Post1=static_cast<int>(MsgType::POST1),
    Post2=static_cast<int>(MsgType::POST2),
    Post3=static_cast<int>(MsgType::POST3),
  };

  static constexpr int _testMsgLen = 64;

  struct SubTestInfo{
    EventID eventId;
    Status status;
    char msg[_testMsgLen];
  };

  struct TestInfo{
    MsgType msgType;
    int subtTestCount;
    SubTestInfo *subTest = nullptr;
  }_testInfo[int(Tests::NumTests)];


  SelfTest(Kiosk *kioskData );
  ~SelfTest() {};

  Status           post( PostType postType );
  void             pollTaskSelfTest( );
  SelfTest::Status Bist( Tests test );
  void             GetTestConditions( int testArray[], int maxTestIndex );
  bool             isPostPassed( );
  void             clearSelfTestError( EventID eventId );
  void             clearAllSelfTestErrors( );

private:

  void printFailureMsg( MsgType const msgType );

  Status testBeanSensors( MsgType const msgType );
  // Status testModbusComm( MsgType const msgType );
  Status testTC( MsgType const msgType );
  Status testBoardRev( MsgType const msgType );
  Status testDrumAgitator( MsgType const msgType );
  Status testMainBlower( MsgType const msgType );
  Status testDigitalOutput( MsgType const msgType );
  Status testBypass( MsgType const msgType );
  Status testBeanCooling( MsgType const msgType );
  Status testBeanGate( MsgType const msgType, Tests test, BeanGate *beanGate, StateBeanSensor& stateBeansensor, uint32_t& beanGateTick );
  void   checkAlerts( );

  Kiosk           *_kiosk{NULL};
  Status          _status = Pending;
  State           _state = StateStartTest;
  StateMotor      _stateDrumAgitator   = StateMotorTest1;
  StateMotor      _stateMainBlower     = StateMotorTest1;
  StateBeanSensor _stateBeanLoadSensor = StateOpen;
  StateBeanSensor _stateBeanDropSensor = StateOpen;
  StateBeanSensor _stateBeanExitSensor = StateOpen;

  uint32_t        _currentTick = 1;
  uint32_t        _startTick = 1;
  uint32_t        _numTcChannels = 0;
  uint32_t        _DrumAgitatorTick = 0;
  uint32_t        _MainBlowerTick = 0;
  uint32_t        _BeanLoadTick = 0;
  uint32_t        _BeanDropTick = 0;
  uint32_t        _BeanExitTick = 0;
  uint32_t        _MaxMotorTick = 10;
  uint32_t        _MaxBinGateWaitTick = 10;

};

