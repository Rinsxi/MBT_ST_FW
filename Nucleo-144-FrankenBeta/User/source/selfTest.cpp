// ---------------------------------------------------------------------------
// selfTest.cpp
//    
// Description: self test class. Used by POST, BIST and AST
//
//  Copyright 2021 Bellwether Coffee
//  Author:   Payman Dadashpour
//  
// Created: 20-Jab-2021
// ---------------------------------------------------------------------------


#include "kiosk.h"
#include "selfTest.h"

SelfTest::SelfTest( Kiosk *kioskData ) :
  _kiosk(kioskData)
{
  _numTcChannels = Constants::numTcChannels(Config::id());
  for(int test = int(Tests::FirstTest); test < int(Tests::NumTests); test++ )
  {

    if( test == int(Tests::TC))
    {
      _testInfo[test].subtTestCount = _numTcChannels;
      _testInfo[test].subTest = new SubTestInfo[ _testInfo[test].subtTestCount];

      for(uint32_t tc = 0; tc < _numTcChannels; tc++)
      {
        _testInfo[test].subTest[tc].eventId = EventID(int(EventID::InletTC) + tc);
        _testInfo[test].subTest[tc].status = Passed;
      }
    }
    else
    {
      /* if subtest is not explicitly  */
      _testInfo[test].subtTestCount = 1;
      _testInfo[test].subTest = new SubTestInfo[1];
      _testInfo[test].subTest[0].status = Passed;
    }
  }

  _testInfo[int(Tests::MainBlower)].subTest[0].eventId      = EventID::MainBlowerCrit;
  _testInfo[int(Tests::DrumAgitatorVFD)].subTest[0].eventId = EventID::DrumAgCritical; // Assign more criticalEvent
  _testInfo[int(Tests::BoardRev)].subTest[0].eventId        = EventID::BoardRev;
  _testInfo[int(Tests::BeanLoad)].subTest[0].eventId        = EventID::BeanLoad;
  _testInfo[int(Tests::BeanDropOpen)].subTest[0].eventId    = EventID::BeanDropOpen;
  _testInfo[int(Tests::BeanExit)].subTest[0].eventId        = EventID::BeanExit;
  _testInfo[int(Tests::ModbusComm)].subTest[0].eventId      = EventID::ModBusComm;
  _testInfo[int(Tests::Bypass)].subTest[0].eventId          = EventID::Bypass;
  _testInfo[int(Tests::BeanCooling)].subTest[0].eventId     = EventID::BeanCooling;   

}

//--------------------------------
//Start a BIST. This will not return the result of the test.
//If a BIST test is running, call it's interface function to force collecting
//status of the test.
//
SelfTest::Status SelfTest::Bist( Tests test )
{

  if( (_kiosk->state() != Kiosk::ST_READY) ||
      not Constants::supportSelfTest(Config::id()))
  {
    return Failed;
  }

  switch (test)
  {
    case Tests::BoardRev:
      testBoardRev(MsgType::BIST);
      break;

    case Tests::TC:
      testTC(MsgType::BIST);
      break;

    case Tests::BeanLoad:
      if( not Config::pyraHW() )  // No sensors so no self test in pyra
      {
        testBeanGate(MsgType::BIST, Tests::BeanLoad, _kiosk->_beanLoad, _stateBeanLoadSensor, _BeanLoadTick);
      }
      break;

    case Tests::BeanDropOpen:
      testBeanGate(MsgType::BIST, Tests::BeanDropOpen, _kiosk->_beanDrop, _stateBeanDropSensor, _BeanDropTick);
      break;

    case Tests::BeanExit:
      break;

    case Tests::DrumAgitatorVFD:
      testDrumAgitator(MsgType::BIST);
      break;

    case Tests::MainBlower:
      testMainBlower(MsgType::BIST);
      break;

    case Tests::BeanCooling:
      testBeanCooling(MsgType::BIST);
      break;

  }
  return Passed;

}

//----------------------------------------------
bool SelfTest::isPostPassed( )
{
  for(int test = int(Tests::FirstTest); test < int(Tests::NumTests); test++ )
  {
    if( _testInfo[test].subTest != nullptr )
    {
      for(int i = 0; i < _testInfo[int(test)].subtTestCount; i++)
      {
        if( _testInfo[test].subTest[i].status == Failed )
        {
          return false;
        }
      }
    }
  }

  return true;
 }

//----------------------------------------------
void SelfTest::clearSelfTestError( EventID eventId)
{
  for(int test = int(Tests::FirstTest); test < int(Tests::NumTests); test++ )
  {
    if( _testInfo[test].subTest != nullptr )
    {
      for(int i = 0; i < _testInfo[int(test)].subtTestCount; i++)
      {
        if( _testInfo[test].subTest[i].eventId == eventId )
        {
          _testInfo[test].subTest[i].status = Passed;
        }

        if(_testInfo[test].subTest[i].eventId == EventID::BeanCooling)
        {
            // Clear self test values stored in nvStorage
            g_nvStore->write( NvStore::Int_coolDurationS, int32_t(0), true );
        }
      }
    }
  }
}

//----------------------------------------------
//POST will check the alerts from previous boots for any error
void SelfTest::checkAlerts( )
{
  for(int event =0; event < int(EventID::NumEvents); event++ )
  {
    if( g_sysMon->isEventFailDetected(EventID(event), EventSeverity::AllBlocked) )
    {
      g_sysMon->printf(MsgType::POST1, "Active alert from last boot:%s\r", g_sysMon->getFailEventMsg(EventID(event)));
    }
  }
}

//----------------------------------------------
void SelfTest::GetTestConditions(int testArray[], int maxTestIndex )
{
  for( int i = 0; i < maxTestIndex ; i++ )
  {
    testArray[i] = 0;
  }

  for(int test = int(Tests::FirstTest); test < int(Tests::NumTests); test++ )
  {
    
    int bit = test;
    int alarmIndex     = (bit / 31);
    uint32_t  bitMask = 1 << (bit % 31);

    if( _testInfo[test].subTest != nullptr )
    {
      for(int i = 0; i <  _testInfo[int(test)].subtTestCount; i++)
      {
        if( _testInfo[test].subTest[i].status == Failed )
        {
          testArray[alarmIndex] |= bitMask;
          break;
        }
      }
    }
  }

}

//--------------------------------
//Print failure result
void SelfTest::printFailureMsg( MsgType const msgType )
{
  for(int test = int(Tests::FirstTest); test < int(Tests::NumTests); test++ )
  {
    if( _testInfo[test].subTest != nullptr )
    {
      for(int i = 0; i <  _testInfo[int(test)].subtTestCount; i++)
      {
        if( _testInfo[test].subTest[i].status == Failed )
        {
          g_sysMon->printf(msgType, "%s - %s\r", g_sysMon->getFailEventMsg(_testInfo[test].subTest[i].eventId),
                                                _testInfo[test].subTest[i].msg );
        }
      }
    }
  }
}
//--------------------------------
//If a BIST test is running, call it's interface function to force collecting
//status of the test.
void SelfTest::pollTaskSelfTest( )
{
  bool failedStatus = false;

  _currentTick++;

  for(int test = int(Tests::FirstTest); test < int(Tests::NumTests); test++ )
  {
    if( _testInfo[test].subTest != nullptr )
    {
      for(int i = 0; i < _testInfo[int(test)].subtTestCount; i++)
      {
        if( _testInfo[test].subTest[i].status == Pending )
        {
          Bist(Tests(test));
        }
        else if( _testInfo[test].subTest[i].status == Failed )
        {
          if( (_currentTick > _startTick + 30)  || (_startTick == 0) )
          {
            failedStatus = true;
            g_sysMon->printf(_testInfo[test].msgType, "%s - %s\r", g_sysMon->getFailEventMsg(_testInfo[test].subTest[i].eventId),
                                                        _testInfo[test].subTest[i].msg );
          }
        }
      }
    }
  }

  _startTick = ( failedStatus ) ?  _currentTick : _startTick;
}

//--------------------------------
void SelfTest::clearAllSelfTestErrors( )
{
  _state = StateClearPostError ;

  for(int test = int(Tests::FirstTest); test < int(Tests::NumTests); test++ )
  {
    if( _testInfo[test].subTest != nullptr )
    {
      for(int i = 0; i < _testInfo[int(test)].subtTestCount; i++)
      {
        _testInfo[test].subTest[i].status = Passed;
      }
    }
  }

  g_sysMon->printf(MsgType::INFO, "Clearing all the self-test errors\r");
}


//--------------------------------
SelfTest::Status SelfTest::testMainBlower( MsgType const msgType )
{
  Status         status = Pending;
  Motor::Status  motorStatus;
  Motor *motor = _kiosk->_mainBlower;
  Tests test = Tests::MainBlower ;
  char *msgBuffer = _testInfo[int(test)].subTest[0].msg;
  EventID eventId = _testInfo[int(test)].subTest[0].eventId;

  _testInfo[int(test)].msgType = msgType;

  if( not Constants::supportSelfTest(Config::id()) )
  {
    return Passed;
  }

  switch ( _stateMainBlower )
  {
    //-- Test 1 is 50Hz speed FWD
    case StateMotorTest1:
    {
      if( ((motorStatus = motor->runBist(Motor::Forward, 500, msgBuffer, _testMsgLen )) != Motor::SelfTestPending ) )
      {
        //If this test passed wait in that state for few seconds and keep checking the speed.
        if ( motorStatus == Motor::Success )
        {
          if( _MainBlowerTick++ >= _MaxMotorTick )
          {
            _stateMainBlower = StateMotorTest2;
            _MainBlowerTick = 0;
          }
        }
        else
        {
          status = Failed;
        }
      }
    }
    break;

    //-- Test 2 stop the motor
    case StateMotorTest2:
    {
      if( ((motorStatus = motor->runBist(Motor::Forward, 0, msgBuffer, _testMsgLen)) != Motor::SelfTestPending ) )
      {
        //If this test passed wait in that state for few seconds and keep checking the speed.
        if ( motorStatus == Motor::Success )
        {
          status = Passed;     //Done with this test
        }
        else
        {
          status = Failed;
        }
      }
    }
    break;
  }

  if( status == Pending )
  {
    //g_sysMon->printf(msgType, "MainBlower test pending ...\r" );
  }
  else
  {
    //prepare for the next test.
    _stateMainBlower = StateMotorTest1;
    _MainBlowerTick = 0;
    //Set the speed back to before test
    motor->setState(Motor::Forward, Constants::VFD_FREQ_READY(Config::id()));

    if( status == Failed)
    {
      g_sysMon->printf(msgType, "%s - %s\r",  g_sysMon->getFailEventMsg(eventId), msgBuffer );
    }
    else if( status == Passed )
    {
      g_sysMon->printf(msgType, "%s\r",  g_sysMon->getPassEventMsg(eventId) );
    }
  }

  _testInfo[int(test)].subTest[0].status = status;

  return status;
}

//--------------------------------
SelfTest::Status SelfTest::testDrumAgitator( MsgType const msgType )
{
  Status         status = Pending;
  Motor::Status  motorStatus;
  Motor *motor = _kiosk->_drumAgitator;
  Tests test = Tests::DrumAgitatorVFD ;
  char *msgBuffer = _testInfo[int(test)].subTest[0].msg;
  EventID eventId = _testInfo[int(test)].subTest[0].eventId;

  _testInfo[int(test)].msgType = msgType;

  if( not Constants::supportSelfTest(Config::id()) )
  {
    return Passed;
  }

  switch ( _stateDrumAgitator )
  {
    //-- Test 1 is 50% speed FWD
    case StateMotorTest1:
    {
      if( ((motorStatus = motor->runBist(Motor::Forward, 500, msgBuffer, _testMsgLen )) != Motor::SelfTestPending ) )
      {
        //If this test passed wait in this state for few seconds and keep checking the speed.
        if ( motorStatus == Motor::Success )
        {
          if( _DrumAgitatorTick++ >= _MaxMotorTick )
          {
            _stateDrumAgitator = StateMotorTest2;
            _DrumAgitatorTick = 0;
          }
        }
        else
        {
          status = Failed;
        }
      }
    }
    break;

    //-- Test 2 stop the motor
    case StateMotorTest2:
    {
      //If motor is already started check the result.
      if( ((motorStatus = motor->runBist(Motor::Forward, 0, msgBuffer, _testMsgLen)) != Motor::SelfTestPending ) )
      {
        //If this test passed go to the next test. Otherwise fail the test.
        if ( motorStatus == Motor::Success )
        {
          _stateDrumAgitator = StateMotorTest3;
          _DrumAgitatorTick = 0;
        }
        else
        {
          status = Failed;
        }
      }
    }

    break;
    //-- Test 3 is 100% speed REV
    case StateMotorTest3:
    {
      //If motor is already started check the result.
      if( ((motorStatus = motor->runBist(Motor::Reverse, 1000, msgBuffer, _testMsgLen)) != Motor::SelfTestPending ) )
      {
        //If this test passed wait in that state for few seconds and keep checking the speed.
        if ( motorStatus == Motor::Success )
        {
          if( _DrumAgitatorTick++ >= _MaxMotorTick )
          {
            status = Passed;
          }
        }
        else
        {
          status = Failed;
        }
      }
    }
    break;
  }

  if( status == Pending )
  {
    //g_sysMon->printf(msgType, "DrumAgitator test pending ...\r" );
  }
  else
  {
    //prepare for the next test.
    _stateDrumAgitator = StateMotorTest1;
    _DrumAgitatorTick = 0;
    //Set the speed back to before test
    motor->setState(Motor::Off);

    if( status == Failed)
    {
      g_sysMon->printf(msgType, "%s - %s\r",  g_sysMon->getFailEventMsg(eventId), msgBuffer );
    }
    else if( status == Passed )
    {
      g_sysMon->printf(msgType, "%s\r",  g_sysMon->getPassEventMsg(eventId));
    }
  }

  _testInfo[int(test)].subTest[0].status = status;
  return status;
}

//--------------------------------
//Check either bean load/drop/exit mechanic,
//by opening it then close it.
SelfTest::Status SelfTest::testBeanGate( MsgType const msgType, Tests test,BeanGate *beanGate, StateBeanSensor& stateBeanSensor, uint32_t& beanGateTick )
{
  Status status = Pending;
  BeanGate::SelfTestStatus beanGateStatus;
  char *msgBuffer = _testInfo[int(test)].subTest[0].msg;
  EventID eventId = _testInfo[int(test)].subTest[0].eventId;

  _testInfo[int(test)].msgType = msgType;

  if( not Constants::supportSelfTest(Config::id()) )
  {
    return Passed;
  }

  switch ( stateBeanSensor )
  {
    //-- Test 1, open the bean-gate
    case StateOpen:
    {
      //Verify sensor is detected and can be opened.
      if( (beanGateStatus =  beanGate->runBIST(BeanGate::Open, msgBuffer, _testMsgLen)) != BeanGate::SelfTestPending )
      {
        //If this test passed go to the next test. Otherwise fail the test and stay in the same state
        if ( beanGateStatus == BeanGate::Success )
        {
          //Wait for few seconds.
          stateBeanSensor = StateWait;
        }
        else
        {
          status = Failed;
        }
      }
    }
    break;

    //-- Keep the gate open for few seconds for visual observation
    case StateWait:
    {
      if( beanGateTick++ >= _MaxBinGateWaitTick )
      {
        //Next test is to close.
        stateBeanSensor = StateClose;
      }
    }
    break;

    //-- Test 2, close the bean-gate
    case StateClose:
    {
      //Verify sensor is detected and can be closed.
      if( (beanGateStatus = beanGate->runBIST(BeanGate::Closed, msgBuffer, _testMsgLen)) != BeanGate::SelfTestPending )
      {
        status = (beanGateStatus == BeanGate::Success ) ? Passed :Failed;
      }
    }
    break;
  }


  if( status == Pending )
  {
    //g_sysMon->printf(msgType, "DrumAgitator test pending ...\r" );
  }
  else
  {
    //prepare for the next test.
    stateBeanSensor = StateOpen;
    beanGateTick = 0;

    if( status == Failed)
    {
      g_sysMon->printf(msgType, "%s - %s\r",  g_sysMon->getFailEventMsg(eventId), msgBuffer );
      g_sysMon->event( msgType, eventId, SysMonResult::Fail, stateBeanSensor );
    }
    else if( status == Passed )
    {
      g_sysMon->printf(msgType, "%s\r",  g_sysMon->getPassEventMsg(eventId));
    }
  }

  _testInfo[int(test)].subTest[0].status = status;
  return status;
}


//--------------------------------
SelfTest::Status SelfTest::testBoardRev( MsgType const msgType )
{
  Status status = Failed;
  Tests test = Tests::BoardRev;
  char *msgBuffer = _testInfo[int(test)].subTest[0].msg;
  EventID eventId = _testInfo[int(test)].subTest[0].eventId;

  _testInfo[int(test)].msgType = msgType;

  if( not Constants::supportSelfTest(Config::id()) )
  {
    return Passed;
  }

  if ( Config::boardRev() != Config::UNKNOWN_PCBA )
  {
    switch( Config::seriesFromID(Config::id()) )
    {
      //-------------
      case Config::PQ:
      case Config::Q:
      {
        if( Config::v1p3() || Config::v1p3p05() || Config::v1p3p1())
        {
          status = Passed;
        }
      }
      break;
      //-------------
      case Config::PR:
      case Config::R:
      {
        if( Config::v2() )
        {
          status = Passed;
        }
      }
      break;
      //-------------
      case Config::PS:
      case Config::S:
      {
        if( Config::sr1Bd() )
        {
          status = Passed;
        }
      }
      break;
    }
  }

  if( status == Passed )
  {
    g_sysMon->printf(msgType, "%s. Rev=%u Model=%s-0x%x id=0x%x.\r", g_sysMon->getPassEventMsg(eventId),
                          Config::boardRev(), Config::modelStr(), Config::seriesFromID(Config::id()), Config::id() );
    if( _kiosk->_options->postClearEvtEnable() )
    {
      g_sysMon->clearEvent(eventId);
    }
  }
  else
  {
    g_sysMon->event( msgType, eventId, SysMonResult::Fail, 0 );
    snprintf(msgBuffer, _testMsgLen, "%s. Rev=%u Model=%.10s-0x%x id=0x%x.", g_sysMon->getFailEventMsg(eventId),
                              Config::boardRev(), Config::modelStr(), Config::seriesFromID(Config::id()), Config::id() );
  }

  _testInfo[int(test)].subTest[0].status = status;

  return status;
}

//--------------------------------
SelfTest::Status SelfTest::testBypass( MsgType const msgType )
{
  bool failed = true;
  Tests test = Tests::Bypass;
  EventID eventId = _testInfo[int(test)].subTest[0].eventId;
  char *msgBuffer = _testInfo[int(test)].subTest[0].msg;

  _testInfo[int(test)].msgType = msgType;

  if( not Constants::supportSelfTest(Config::id()) )
  {
    return Passed;
  }

  failed = not _kiosk->_bypass->enabled();

  if( failed )
  {
    snprintf(msgBuffer, _testMsgLen, "Init failed");
    g_sysMon->event( msgType, eventId, SysMonResult::Fail, 0 );
  }
  else
  {
    g_sysMon->printf(msgType, "%s\r", g_sysMon->getPassEventMsg(eventId));
    if( _kiosk->_options->postClearEvtEnable() )
    {
      g_sysMon->clearEvent(eventId);
    }
  }

  _testInfo[int(test)].subTest[0].status = failed ? Failed : Passed;

  return _testInfo[int(test)].subTest[0].status;

}


//--------------------------------
SelfTest::Status SelfTest::testTC( MsgType const msgType )
{
  Status status = Passed;
  Tests test = Tests::TC;

  if( not Constants::supportSelfTest(Config::id()) )
  {
    return Passed;
  }

  _testInfo[int(test)].msgType = msgType;

  //---- Testing TCs ------
  for(uint32_t tc = 0; tc < _numTcChannels; tc++)
  {

    char *msgBuffer = _testInfo[int(test)].subTest[tc].msg;
    if( _kiosk->_tempSensor[TempSensor::Name(tc)]->selfTest(msgType, msgBuffer, _testMsgLen) != TempSensor::SUCCESS )
    {
      status = Failed;
      _testInfo[int(test)].subTest[tc].status = status;
    }
    else if( _kiosk->_options->postClearTcEvtEnable() )
    {
      g_sysMon->clearEvent(_testInfo[int(test)].subTest[tc].eventId);
    }
  }

  if( status == Passed )
  {
    g_sysMon->printf(msgType, "All TC are OK.\r");
  }

  return status;
}

//--------------------------------
// This function will check that position of the 3 bean sensors are correct
// after the boot.
// This test is during POST
SelfTest::Status SelfTest::testBeanSensors( MsgType const msgType )
{
  Status status = Passed;
  BeanGate::Status sensorState;
  Tests test;
  char *msgBuffer;
  EventID eventId;

  if( not Constants::supportSelfTest(Config::id()) )
  {
    return Passed;
  }

  // Bean load test
  test = Tests::BeanLoad ;
  _testInfo[int(test)].msgType = msgType;
  msgBuffer = _testInfo[int(test)].subTest[0].msg;
  eventId = _testInfo[int(test)].subTest[0].eventId;
  if ( (sensorState = _kiosk->_beanLoad->status()) != BeanGate::Closed )
  {

    snprintf(msgBuffer, _testMsgLen, "State[E=%u  A=%u]" , BeanGate::Closed , sensorState);
    status = Failed;
    _testInfo[int(test)].subTest[0].status = status;
    g_sysMon->event( msgType, eventId, SysMonResult::Fail, 0 );
  }
  else
  {
    g_sysMon->printf(msgType, "%s\r",  g_sysMon->getPassEventMsg(eventId) );
    if( _kiosk->_options->postClearEvtEnable() )
    {
      g_sysMon->clearEvent(eventId);
    }
  }

  // Bean Drop test
  test = Tests::BeanDropOpen ;
  _testInfo[int(test)].msgType = msgType;
  msgBuffer = _testInfo[int(test)].subTest[0].msg;
  eventId = _testInfo[int(test)].subTest[0].eventId;
  
  if( _kiosk->_beanDrop )
  {
    sensorState = _kiosk->_beanDrop->status();
  }
  else
  {
    sensorState = BeanGate::Error;
  }

  if ( sensorState != BeanGate::Closed )
  {
    snprintf(msgBuffer, _testMsgLen , "State[E=%u  A=%u]",  BeanGate::Closed , sensorState);
    status = Failed;
    _testInfo[int(test)].subTest[0].status = status;
    g_sysMon->event( msgType, eventId, SysMonResult::Fail, 0 );
  }
  else
  {
    g_sysMon->printf(msgType, "%s\r",  g_sysMon->getPassEventMsg(eventId) );
    if( _kiosk->_options->postClearEvtEnable() )
    {
      g_sysMon->clearEvent(eventId);
    }
  }

  return status;
}

SelfTest::Status SelfTest::testBeanCooling( MsgType const msgType )
{
  bool failed = false;
  Tests test = Tests::BeanCooling;
  char *msgBuffer = _testInfo[int(test)].subTest[0].msg;
  EventID eventId = _testInfo[int(test)].subTest[0].eventId;
  int32_t lastCoolDurationS;

  _testInfo[int(test)].msgType = msgType;

  if( not Constants::supportSelfTest(Config::id()) )
  {
    return Passed;
  }

  g_nvStore->read( NvStore::Int_coolDurationS, lastCoolDurationS );
  failed =  lastCoolDurationS == -1; // -1 means we never reached 100F

  if( failed )
  {
    snprintf(msgBuffer, _testMsgLen, "Safe cooling performance failed.");
    g_sysMon->event( msgType, eventId, SysMonResult::Fail, lastCoolDurationS );
  }
  else
  {
    g_sysMon->printf(msgType, "%s\r", g_sysMon->getPassEventMsg(eventId));
    if( _kiosk->_options->postClearEvtEnable() )
    {
      g_sysMon->clearEvent(eventId);
    }
  }

  _testInfo[int(test)].subTest[0].status = failed ? Failed : Passed;

  return _testInfo[int(test)].subTest[0].status;
}
//-------------------------------------
//-------------------------------------
SelfTest::Status SelfTest::post( PostType postType )
{
  MsgType const msgType = MsgType(postType);

  switch ( _state )
  {
  //-----------------------
    case StateStartTest:
    {
      _status = Passed;

      //--post1
      if(postType == Post1)
      {
        checkAlerts();

        if( testBoardRev(msgType) == Failed )
        {
          _status = Failed;
        }
        _state =  (_status == Passed ) ?  StateStartTest : StatePostError;
      }
      //--post2
      else if(postType == Post2)
      {

        if( testTC( msgType ) == Failed )
        {
          _status = Failed;
        }

        _state = StateStartTest; // Post2 does not go to StatePostError
      }
      //--post3
      else if(postType == Post3)
      {
        if( testBeanSensors( msgType ) == Failed )
        {
          _status = Failed;
        }
        // if( testModbusComm( msgType ) == Failed )
        // {
        //   _status = Failed;
        // }
        if( testBypass( msgType ) == Failed )
        {
          _status = Failed;
        }
        if( testBeanCooling(msgType) == Failed )
        {
          _status = Failed;
        }

        _state = StateStartTest;    // Post3 does not go to StatePostError
      }

      _startTick = 0;
    }
    break;
    //-----------------------
    case StatePostError:
    {
      if( (_currentTick > _startTick + 5)  || (_startTick == 0) )
      {
        _startTick = _currentTick;
        printFailureMsg(msgType);
      }
    }
    break;
    //-----------------------
    case StateClearPostError:
    {
      _state = StateStartTest;
      _status = Passed;
    }
    break;
    //-----------------------
    default:
    {
      g_sysMon->printf(msgType,"Wrong state . State=%u\r", _state);
      _status = Failed;
      _state = StatePostError;
    }
    break;
  }

  _currentTick++;

  return _status;
}
