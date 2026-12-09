#include "ST_RESET_StateMachine.h"
#include "kiosk.h"

ST_RESET_internalEventManager::Event ST_RESET_internalEventManager::getEvent(){
return static_cast<Event>(_queuePtr->getValue());
}

void ST_RESET_StateMachine::run(EventManager::Event event, uint32_t curTime){
  // If top level passes in STATE_FINISHED execute exit logic throught the state machine
  if (event == EventManager::Event::STATE_FINISHED) { currentState = State::EXIT; };

  ST_RESET_internalEventManager::Event internal_event = ST_RESET_internalEventManager::Event::NO_EVENT; 
  //external events take priority over internal events
  if(event == EventManager::Event::NO_EVENT){
    internal_event = _internalEventManager.getEvent();
  }

  // run timers
  // timer1 has external context, timeouts can be seen by top level
  // internalTimer1 timeouts are only accessible within this substatemachine
  _timer1.run(curTime);
  _internalTimer1.run(curTime);
  
  nextState = currentState;
  
  switch(currentState){
    case State::ENTRY:
       _kiosk->_stateTick = 0;
#if 0
      if (!_kiosk->_fwDebug && _kiosk->_opto[Opto::USER_SW]->logic() ){
        _kiosk->_fwDebug = true;
        g_sysMon->printf("--> Debug enabled\r");
      }
#endif
      _kiosk->_temperatureControlOff();

      _kiosk->logVersion();

      //Run the post1. Assumption here is that post1 is getting completed and not differed
      //( does not return pending).
      //PS:If post1 failed, do we need to break to avoid running the rest of the
      //code in ST_RESET?
      if( not _kiosk->_post1Passed && (_kiosk->_selfTest->post(SelfTest::Post1) == SelfTest::Passed))
      {
        _kiosk->_post1Passed = true;
      }

      _kiosk->testModeChange();
      _kiosk->roasterOptionsChange();

      g_sysMon->printf("\r");

      _kiosk->verifyMotorDriverChips();

      g_sysMon->printf("TC Status: ");
      for (int i=0; i<TempSensor::SIZE_TEMP_ARRAY; i++){
        //TempSensor::Name name = TempSensor::logList(i);

        if( _kiosk->_tempSensor[TempSensor::Name(i)]->tcExists() )
        {
          g_sysMon->printf( " 0x%02x,", _kiosk->_tempSensor[TempSensor::Name(i)]->reg( MCP960x::STATUS ) ); // units = oF
        }
      }
      g_sysMon->printf("\r");
      g_sysMon->printf("boardRev = %s\r", Config::boardRevStr() );
     
      if(_kiosk->_testSync){
        _kiosk->_testSync->disable();
      }
      nextState = State::WAITING;
      break;

    case State::WAITING:
      //launch timer
      _internalTimer1.init(6000 * millisecond, ST_RESET_internalEventManager::Event::INTERNAL_TIMEOUT1, true);
      nextState = State::MAIN;
      break;

    case State::MAIN:
      switch(internal_event){
        case ST_RESET_internalEventManager::Event::INTERNAL_TIMEOUT1:
          if(_kiosk->_post1Passed ){ 
            _kiosk->_osReset = true;
            
            _externalEventManager.emitEvent(EventManager::Event::TRANSITION_STANDBY);
          }
          else{
            // retry
            if( not _kiosk->_post1Passed && (_kiosk->_selfTest->post(SelfTest::Post1) == SelfTest::Passed))
            {
              _kiosk->_post1Passed = true;
            }
            _internalTimer1.init(6000 * millisecond, ST_RESET_internalEventManager::Event::INTERNAL_TIMEOUT1, true);
          }
          break;  
        default:
          break;
      }
      break;

    case State::EXIT:
      //clean up event buffer
      _internalEventManager.clearAllEvents();
      //disable all timers
      _timer1.disable();
      _internalTimer1.disable();

      nextState = State::ENTRY;
      break;
  }
  
  currentState = nextState;

}
