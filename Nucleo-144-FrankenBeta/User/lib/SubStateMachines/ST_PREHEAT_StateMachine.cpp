#include "ST_PREHEAT_StateMachine.h"
#include "StateMachineEvent.h"
#include "kiosk.h"
#include "systemMonitor.h"

#define SUBSTATE_HSM_LOG

#ifdef SUBSTATE_HSM_LOG

namespace{
  // these must match the order defined in the header file
  char const * const _StateNameStr[]{
        "ENTRY",
        "WAITING_FOR_STABLE_MAIN_BLOWER",
        "WAITING_FOR_ROAST_CURVE",
        "HEATING_DRUM_AND_INLET",
        "HEATING_INLET",
        "HEATING_DRUM",
        "ROAST_READY",
        "EXIT"
  };

}

#define HSM_LOG(...) \
do {  \
  g_sysMon->printf("Preheat curState:%s nextState %s : ",_StateNameStr[static_cast<uint8_t>(currentState)],_StateNameStr[static_cast<uint8_t>(nextState)]);\
  g_sysMon->printf(__VA_ARGS__);                                                     \
  g_sysMon->printf("\r");                                                            \
} while(false)

#else
#define HSM_LOG(...) //empty line 
#endif

#define EXTRA_LOG(enable, ...)              \
if(enable)                                  \
{                                           \
  g_sysMon->printf(__VA_ARGS__);            \
}                                           \



ST_PREHEAT_internalEventManager::Event ST_PREHEAT_internalEventManager::getEvent(){
  return static_cast<Event>(_queuePtr->getValue());
}

bool ST_PREHEAT_internalEventManager::emitEvent(ST_PREHEAT_internalEventManager::Event eventToEmit){ 
  return _queuePtr->addValue(static_cast<uint8_t>(eventToEmit));
}

void ST_PREHEAT_StateMachine::run(EventManager::Event event, uint32_t curTime){
  // in the event that external process triggers STATE_FINISHED, go directly to Exit
  if (event == EventManager::Event::STATE_FINISHED) { currentState = State::EXIT; };

  ST_PREHEAT_internalEventManager::Event internal_event = ST_PREHEAT_internalEventManager::Event::NO_EVENT; 
  //external events take priority over internal events
  if(event == EventManager::Event::NO_EVENT){
    internal_event = _internalEventManager.getEvent();
    if (internal_event != ST_PREHEAT_internalEventManager::Event::NO_EVENT && internal_event != ST_PREHEAT_internalEventManager::Event::TICK){
      HSM_LOG(" internal_event: %d", static_cast<uint8_t>(internal_event));
    }
  }
  
  // static bool transition = true; //just for logging
  //run timers
  _timer1.run(curTime);
  _internalTimer1.run(curTime);
  _internalTimer2.run(curTime);
  _internalTimer3.run(curTime);
  _internalTimer4.run(curTime);
  _internalTimer5.run(curTime);
   
  nextState = currentState;

  switch(currentState){
    case State::ENTRY:
      _kiosk->printLogHeader();//Calling this here to ensure it is printed log header before the state machine starts,RFW-990.
      _kiosk->_stateTick = 0;
      {
        char str[15];
        Config::getMfgDateStr( str, sizeof(str) );
        g_sysMon->printf("Manufacturing Date %s\r", str );
      };
      _kiosk->_mainBlowerStarter->startMotorInIdle();
      _kiosk->_airController->setMaxDutyCycle(Constants::maxAirHeaterDutyCycle(Config::id(), _kiosk->_acVoltage->vIn() ));
      //inletPID output controls aircontroller setpoint, set max temp sets the max value on the pid output 
      //aircontroller setpoint in order to use the integrator windup avoidance built into the pid object
      // _kiosk->_inletPID->setMaxTemp();
      _kiosk->_inletPID->setMaxTarget(Units::degFtoC( Constants::tempMaxInletF(Config::id())));

      //close and then open bypass in order to ensure position without too much overstepping
      _kiosk->_bypass->goToPosition(_kiosk->_bypass->closedPos());  

      _kiosk->_beanLoad->execOK(BeanGate::CLOSE);
      _kiosk->_beanDrop->execOK(BeanGate::CLOSE);

      // Turn on the drum agitator
      _kiosk->_drumAgitator->setState( Motor::Forward, Constants::DRUM_AGITATOR_FAST_PWM(Config::id()) );

      _internalTimer4.init(15000 * millisecond, ST_PREHEAT_internalEventManager::Event::MAIN_BLOWER_TIMEOUT, curTime); 
      HSM_LOG("");

      // exhaustBlowers checked in ASTbldcDrivers() no longer needed here
      // confirmExhaustBldcHealth();

      if( Kiosk::RoasterHotTest & _kiosk->_testMode )
      {
        _kiosk->_beanLoad->beansConfirmedInHopper(true);// do not raise bean confirmation event if we are in hottest
        // _kiosk->_tray->empty();
        // Instead of manually changing 
        g_sysMon->printf( MsgType::INFO, "Hot Test Mode active, Blu disabled and DrumEmpty suppressed\r");
      }
      // this->entrySubState();
      //
      nextState = State::WAITING_FOR_STABLE_MAIN_BLOWER;
      break;
    
    case State::WAITING_FOR_STABLE_MAIN_BLOWER:
      switch(internal_event){
        case ST_PREHEAT_internalEventManager::Event::MAIN_BLOWER_STABLE:
          //clear alarm if it exists
          g_sysMon->event( MsgType::AST, EventID::MainBlowerCrit, false, 0 );
          _kiosk->_mainBlower->setSpeed(Constants::PH_MAIN_BLOWER_MIN_SPEED(Config::id()), false);
          this->entrySubState();
          // _kiosk->_stateTick = 0;

          //Launch Timers
          _internalTimer1.init(2000  * millisecond, ST_PREHEAT_internalEventManager::Event::TIMEOUT1, curTime);
          _internalTimer2.init(10000 * millisecond, ST_PREHEAT_internalEventManager::Event::TIMEOUT2, curTime);
          _internalTimer3.init(1000  * millisecond, ST_PREHEAT_internalEventManager::Event::TICK, curTime, false); //repeating timer

          _internalTimer5.init( Constants::preheatRoastCurveTimeoutMillis() * millisecond, ST_PREHEAT_internalEventManager::Event::ROAST_CURVE_TIMEOUT, curTime);
          nextState = State::WAITING_FOR_ROAST_CURVE;
          break;

        default:
          if( _kiosk->_mainBlowerStarter->motorRunningAndStable() ){
            _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::MAIN_BLOWER_STABLE);
          }
          break;
      }
      break;

    case State::WAITING_FOR_ROAST_CURVE:
      switch (internal_event) {
        case ST_PREHEAT_internalEventManager::Event::ROAST_CURVE_RECEIVED:
          _kiosk->_airController->setMaxTarget(Units::degFtoC( Constants::tempPreheatMaxAirDefaultF(Config::id())) );    
          _kiosk->_airController->targetControl(TargetMode::Normal, Units::degFtoC( Constants::tempPreheatMaxAirDefaultF(Config::id())));   
          /* turn on heater relay and enable pwm after setting target*/
          _kiosk->_heater->setHeaterState(Heater::HeaterState::On); 

          // clear roast curve alarm
          g_sysMon->event( MsgType::AST, EventID::RoastCurve, not _kiosk->_roaster->roastCurveValid(), 0 );

          // must update inlet setpoint on entry or it will default to 32 for the first second of operation, leading to erroneous roast_ready state entry
          // add boost temp for preheat
          this->updateInletSetpoint( Constants::preheatInletBoostF(Config::id()) );
          if (_kiosk->_forceRoastReady){
            //test mode
            nextState = State::ROAST_READY;
          }
          else { 
            nextState = State::HEATING_DRUM_AND_INLET;
          }
          
          break;

        case ST_PREHEAT_internalEventManager::Event::ROAST_CURVE_TIMEOUT:
          g_sysMon->event( MsgType::AST, EventID::RoastCurve, not _kiosk->_roaster->roastCurveValid(), 0 );
          // raise roast curve alarm

          break;

        default:
          if( _kiosk->_roaster->roastCurveValid() ){
             _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::ROAST_CURVE_RECEIVED);
          }
          
          // replicating this behavior from Heating_drum_and_inlet to make sure that we heat the drum even if 
          // waiting a while for the roast curve, this wont happen until PWM is enabled anyway
          if (_kiosk->_heaterBypassStepperGate == nullptr ||
              _kiosk->_heaterBypassStepperGate->getState() != StepperGate::GateState::CLOSING ){
            _kiosk->_bypass->goToPosition(_kiosk->_bypass->openPos());  
          }
          break;
          
      
      } 

      break;

    case State::HEATING_DRUM_AND_INLET:
      // First respond to events
      switch(internal_event){
        case ST_PREHEAT_internalEventManager::Event::DRUM_ABOVE_SETPOINT:
          { // RFW-846 always flip bypass and wait for bypExit
            // else open bypass and go to heat inlet
            nextState = State::HEATING_INLET;
          }
          break;

        default:
          if (_kiosk->_heaterBypassStepperGate == nullptr ||
              _kiosk->_heaterBypassStepperGate->getState() != StepperGate::GateState::CLOSING ){
            _kiosk->_bypass->goToPosition(_kiosk->_bypass->openPos());  
          }
          // place event checkers here, means we only check for new events whe not processing one
          // check drum temp and inlet temp
          // if drumtemp reaches setpoint emit drum_above_setpoint 
          if (_kiosk->_roastLimiter->tempC() > _kiosk->_roaster->preheatTarget()){
             _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::DRUM_ABOVE_SETPOINT);
          }
          break;
      }
      break;


    case State::HEATING_INLET:
      if(_stateEntry){
        _kiosk->_bypass->goToPosition(_kiosk->_bypass->closedPos());  
        _internalTimer4.init(600 * 1000 * millisecond, ST_PREHEAT_internalEventManager::Event::INLET_HEATING_TIMEOUT, curTime);
        _internalTimer5.init(60 * 1000 * millisecond, ST_PREHEAT_internalEventManager::Event::BYPASS_MOVEMENT_COMPLETE, curTime); 
      }

     // check drum temp and inlet temp
     // close bypass ?
      switch(internal_event){
        case ST_PREHEAT_internalEventManager::Event::BYPASS_MOVEMENT_COMPLETE:
          //check bypassExit to Inlet Delta
          _bypassMovementComplete = true;
          AST_bypass(0);
          break;
        case ST_PREHEAT_internalEventManager::Event::INLET_ABOVE_SETPOINT:
        case ST_PREHEAT_internalEventManager::Event::INLET_HEATING_TIMEOUT:
          // either achieve inlet target or timeout and enter roast_ready
          // _kiosk->_bypass->goToPosition(_kiosk->_bypass->closedPos());  
          nextState = State::ROAST_READY;
          //Set the _stateTickAtRoastReady with current tick to calculate the preheat timeout
          _kiosk->_stateTickAtRoastReady    = _kiosk->_stateTick;

          break;
          
        default:
          if( _bypassMovementComplete && float(_kiosk->_inletPID->tempC())/float(_kiosk->_inletPID->getTarget()) > 0.97){
             _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::INLET_ABOVE_SETPOINT);
          }
          break;
      }

      break; 

    case State::ROAST_READY:
    {
      if (_stateEntry)
      {
        //check bypassExit to Inlet Delta
        AST_bypass(25);
        //reset flag
        _bypassMovementComplete = false;
        _mainBlowerSpeedDelayActive = false;
        // unfreeze aircontroller target to allow inletPID to handle it
        _kiosk->_airController->targetControl(TargetMode::Normal, _kiosk->_inletPID->getOutput()); 
      }
      // check drum temp and inlet temp
      // close bypass ?
      switch(internal_event)
      {
        case ST_PREHEAT_internalEventManager::Event::MAIN_BLOWER_SPEED_CHANGE_FINISHED:// Main blower speed change event
        {
          // This event is triggered by the main blower speed change timer. Once the main blower speed is set to the roastready speed, we can proceed to roast ready state.
          // unfreeze aircontroller target to allow inletPID to handle it, 
          // already handled on transition into roast ready but re-stated here as failsafe
          _kiosk->_airController->targetControl(TargetMode::Normal, _kiosk->_inletPID->getOutput()); 

          _kiosk->_roastDrumBusy = true;
          _kiosk->_displayMaxDeltaT();
          // Must correct the TC _before_ we get to the roast state
          _kiosk->_roastLimiter->setTempSensor( _kiosk->_roastTempSensor );
          _kiosk->phDone();

          _kiosk->Roast_Event();
          break;
        }
        case ST_PREHEAT_internalEventManager::Event::TICK:
        { 
          Kiosk::PreheatStatus status = _kiosk->preheatStatus();
          EXTRA_LOG(_toggleLogging, "Preheat Status: %s, Roast Request: %d, Critical Failure: %d, Blower Delay: %d\r", _kiosk->strPreheatStatus[static_cast<uint8_t>(status)], _kiosk->_roastRequestPending, g_sysMon->isRoasterInCriticalFailure( EventSeverity::RoastBlocked, false ), _mainBlowerSpeedDelayActive);
          /* check for ready state transition once per tick  */
          if( status == Kiosk::Ready
              && _kiosk->_roastRequestPending
              && not g_sysMon->isRoasterInCriticalFailure( EventSeverity::RoastBlocked, false ) 
              && not _mainBlowerSpeedDelayActive
          )
          {
            _mainBlowerSpeedDelayActive = true;
            // Set blower speed to MAIN_BLOWER_SPEED_BEFORE_ROAST_READY PWM
            _kiosk->_mainBlower->setSpeed(Constants::MAIN_BLOWER_SPEED_BEFORE_ROAST_READY(Config::id()) , false);
            g_sysMon->printf("ROAST_READY: Blower set to %d PWM for %d seconds\r", Constants::MAIN_BLOWER_SPEED_BEFORE_ROAST_READY(Config::id()),
                                                                                      Constants::MAIN_BLOWER_SPD_RR_TIME_S(Config::id()) );
            // Start a timer for 15 seconds
            _internalTimer4.init(Constants::MAIN_BLOWER_SPD_RR_TIME_S(Config::id())  * 1000 * millisecond, ST_PREHEAT_internalEventManager::Event::MAIN_BLOWER_SPEED_CHANGE_FINISHED, curTime);
          }
          break;
        }
        default:
        {
          break;
        }
      }
      break;
    }
    case State::EXIT:
    {
      //clean up
      _internalEventManager.clearAllEvents();
      //disable all timers
      _timer1.disable();
      _internalTimer1.disable();
      _internalTimer2.disable();
      _internalTimer3.disable();
      _internalTimer4.disable();
      _internalTimer5.disable();

      // call update inlet setpoint without preheat boost
      this->updateInletSetpoint(0);
      // _kiosk->_inletPID->targetControl(TargetMode::Normal, _kiosk->_inletPID->getTarget());
      heatStarted = false; 
      // inletTempC = 0;
      
      nextState = State::ENTRY;
      break;
    }
    default:
    {
      break;
    }
  }
  
  // here respond to internal events regardless of state
  switch(internal_event){
    case ST_PREHEAT_internalEventManager::Event::TIMEOUT1:
      _kiosk->logTCretries( true );
      //start heating
      _kiosk->phStartHeat();
      // set roastPWM and mainBLower speed
      {
        if( not _kiosk->doMainBlowerTest() ) {
          int speed = _kiosk->_options->PH_VFD_MAX_FREQ(Config::id());
          _kiosk->_mainBlower->setSpeed(speed, false);
        }
      }
      heatStarted = true;
      break;

    case ST_PREHEAT_internalEventManager::Event::TIMEOUT2:
      break;
      

    case ST_PREHEAT_internalEventManager::Event::TICK:
    {
        
        
        if (heatStarted){ _kiosk->_heatingTick++; };
      //Update preheat interlocks
      _kiosk->ASTpreheat();
      
      //test main blower stability
      // if( currentState >= State::WAITING_FOR_ROAST_CURVE ){
      //   if( _kiosk->_mainBlowerBldcDriver ){
      //     uint16_t speed = _kiosk->_mainBlowerBldcDriver->getMeasuredSpeed();
      //     if( speed == 0 || speed == 1 ){
      //       g_sysMon->event( MsgType::AST, EventID::MainBlowerRuntime, true, 0 );
      //     }
      //     else{
      //       g_sysMon->event( MsgType::AST, EventID::MainBlowerRuntime, false, 0 );
      //     }
      //   }
      // }
      //update inletPID and aircontroller setpoint in the event of roast curve changed
      this->updateInletSetpoint( Constants::preheatInletBoostF(Config::id()) );

      break;
    }

    case ST_PREHEAT_internalEventManager::Event::NEW_VIN_MEASUREMENT:
      _kiosk->_airController->setMaxDutyCycle(Constants::maxAirHeaterDutyCycle(Config::id(), _kiosk->_acVoltage->vIn() ));

      break;

    default:

      if( _kiosk->_acVoltage->vInNewMeasurement() )
      {
        _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::NEW_VIN_MEASUREMENT);
      }

      break;
  }  
  
  if (currentState != nextState){
    // just for logging
    HSM_LOG("");
    _stateEntry = true;
  } else {
    _stateEntry = false;
  }

  currentState = nextState;

}

void ST_PREHEAT_StateMachine::AST_bypass(const int deltaTempFdeg ){

  float inletTempC, bypassExitTempC;
  bool fail = (TempSensor::SUCCESS == _kiosk->_tempSensor[TempSensor::TEMP_BLWR_INLT]->getFValue( inletTempC ) )
           && (TempSensor::SUCCESS == _kiosk->_tempSensor[TempSensor::TEMP_BYPASS_EXIT]->getFValue( bypassExitTempC ) )
           && (bypassExitTempC < (inletTempC + Units::deltaFtoC( deltaTempFdeg ) ));

  g_sysMon->event( MsgType::AST, EventID::BypassStuck, fail, 0 );
}

void ST_PREHEAT_StateMachine::confirmExhaustBldcHealth(){
  if( _kiosk->_coolerBldc ){
    uint16_t speed = _kiosk->_coolerBldc->getMeasuredSpeed();
    if( speed == 0 || speed == 1 ){
        g_sysMon->event( MsgType::AST, EventID::ExhaustBlowerCrit, true, 0 );
        _kiosk->Shutdown_Event();
    }
  }

  if( _kiosk->_coolerBldcTwo ){
    uint16_t speed = _kiosk->_coolerBldcTwo->getMeasuredSpeed();
    if( speed == 0 || speed == 1 ){
        g_sysMon->event( MsgType::AST, EventID::ExhaustBlowerCrit, true, 0 );
        _kiosk->Shutdown_Event();
    }
  }

}

void ST_PREHEAT_StateMachine::updateInletSetpoint( int boostTempF ){ //default arg is 0

  if(_kiosk->_finalRoastTemp){

    // 20221121 update: Having _auxTargetTempC a state variable is a problem because it is a second
    // and sometimes wrong source of the truth. Eliminating it and switching to only using the
    // target temp kept in the PID
    // Get the auxtgt setpoint as a simple delta of the final roast temp.
    float inletTargetTempC = _kiosk->_finalRoastTemp + Units::deltaFtoC( Constants::tempDeltaAuxF(Config::id()) + boostTempF);

    // no need to clamp at max, setMaxTarget above handles that
    // On<ly make sure we don't go below the min
    if( Units::degFtoC(Constants::tempMaxAuxMinF(Config::id())) >= inletTargetTempC ) {
      inletTargetTempC = Units::degFtoC(Constants::tempMaxAuxMinF(Config::id()));
    }
    // set max duty cycle sets the max output which in this case should be the max possible set point for the aircontroller
    _kiosk->_inletPID->setMaxDutyCycle( Units::degFtoC( Constants::tempPreheatMaxAirDefaultF(Config::id()) ));
    _kiosk->_inletPID->setMaxTarget(Units::degFtoC( Constants::tempMaxInletF(Config::id()) + boostTempF ));
    _kiosk->_inletPID->targetControl(TargetMode::Normal, inletTargetTempC);

    _kiosk->_airController->targetControl(TargetMode::Normal, _kiosk->_inletPID->getOutput()); 
    if(_kiosk->LogInletSettings & _kiosk->_testMode )
    {
      g_sysMon->printf( MsgType::INFO, "2-InletPID->targetControl(TargetMode::Frozen, %5.1fF)\r",
        Units::fDegCtoF(inletTargetTempC) );
    }
  }
}

void ST_PREHEAT_StateMachine::entrySubState(){
  {
    // Do initial preperation, but do not enable any heat, that can only heppen once we afre at a satisfactory temperature
    // _kiosk->_eventTick                = 0;
    // use initial falling to show roast ready on plot
    _kiosk->_roastCurveInitialFalling = true;

    _kiosk->_coolRequestPending       = false;
    _kiosk->_roastReady               = Kiosk::StStageOneReady;
    _kiosk->_stateTickAtRoastReady    = 0;    // 0 indicates not yet roast ready, could eliminate that redundant state variable

    // Close it now, let the preheat decide how to deploy....
    _kiosk->_bypass->goToPosition(_kiosk->_bypass->closedPos());  // this is a no-op if bypass initializing...

    // Change roaster Servo sensor to drum bottom
    if( Constants::useFofDrumAndFront(Config::id()) ){
      _kiosk->_roastLimiter->setCoefficients(_kiosk->_preheatCoefficients[0], _kiosk->_preheatCoefficients[1]);
      _kiosk->_roastLimiter->setTempSensor(_kiosk->_tempSensor[TempSensor::TEMP_DRUM_SKIN_BOTTOM], _kiosk->_tempSensor[TempSensor::TEMP_FRONT_BEAN_PROBE]);
    }else{
      _kiosk->_roastLimiter->setTempSensor(_kiosk->_tempSensor[TempSensor::TEMP_DRUM_SKIN_BOTTOM]);
    }

    for (uint32_t i = 0; i < (sizeof(_kiosk->_maxDeltaT) / sizeof(_kiosk->_maxDeltaT[0]) ); i++ ){
      _kiosk->_maxDeltaT[i] = -500.0;
    }
    _kiosk->_srpCount = 0;
    _kiosk->_preCooling       = false;
    _kiosk->_preCoolNeeded    = false;
    _kiosk->_roastIntCleared  = false;
    
    if( !_kiosk->beansInCooler() ){
      _kiosk->_coolerBlower->setSpeed(Constants::COOLER_BLOWER_PH_PWM(Config::id()));
    }

    _kiosk->_roastReadyCount      = 0;
    _kiosk->_roastReadyConditions = 0;

    _kiosk->_peakRoastCriteria    = 0.0;

    // Restore the PID parameters to defaults
    _kiosk->_airController->loadDefaultParams();
    {
      _kiosk->_roastLimiter->loadDefaultParams();
      if( false ){
          // use this for quick change, but final commit should update constants.h
        int kp, ki, kd;
        _kiosk->_roastLimiter->getParams( kp, ki, kd );
        _kiosk->_roastLimiter->setParams( kp, ki, kd );
      }
      _kiosk->_roastLimiter->setMaxTemp(_kiosk->_roastLimiter->getMaxDefaultTemp());
      _kiosk->_roastLimiter->negativeIerr(true); // may need this if we re-institute offset!
      _kiosk->_preheatOffset   = Units::deltaFtoC(
                Config::pyraHW()
                ? 0
                : 25
                );    
           
 
      _kiosk->_drumPositiveMargin = Units::deltaFtoC(Constants::roastReadyMaxDeltaF(Config::id()) );
      _kiosk->_drumNegativeMargin = Units::deltaFtoC(0);
    }

    _kiosk->_inletPID->loadDefaultParams();
    if( false ){
      // use this for quick change, but final commit should update constants.h
      int kp, ki, kd;
      _kiosk->_inletPID->getParams( kp, ki, kd );
      _kiosk->_inletPID->setParams( kp, ki, kd );
    }

    // _kiosk->_inletPID->setMaxDutyCycle( Constants::auxMaxPreheatPWM(Config::id()) );
    if( _kiosk->LogInletSettings & _kiosk->_testMode )
    {
      g_sysMon->printf( MsgType::INFO, "1-InletPID->setMaxDutyCycle(%d)\r", Constants::auxMaxPreheatPWM(Config::id()) );
    }

    // The max must be set in the controller to handle over temperature shutdown for the aux heater
    // _kiosk->_inletPID->setMaxTarget(Units::degFtoC( Constants::tempMaxInletF(Config::id())));


    _kiosk->_mainBlower->setState(Motor::On, true, Constants::VFD_FREQ_COOL(Config::id()));

    // Set the bean management hardware to closed (load, drop, exit)
    //_beanLoad->execOK(BeanLoad::INIT);

    // Ensure the bean load mechanism is closed
    _kiosk->_beanLoad->execOK(BeanGate::CLOSE);

    // Ensure the Bean Drop door is closed
    _kiosk->_beanDrop->execOK(BeanGate::CLOSE);

    if( !_kiosk->beansInCooler() ){
    }

    if( not Constants::useBypassForPreheat(Config::id()) ){
      _kiosk->_bypass->goToPosition( _kiosk->_bypass->closedPos() );
    }

    _kiosk->_heatingTick = 0;

    _kiosk->_inletPID->setAltSensor( _kiosk->_tempSensor[TempSensor::TEMP_BYPASS_EXIT] );

    if (not _kiosk->_roaster->preheatTarget(_kiosk->_preheatTarget)){
      g_sysMon->printf("Preheat temp not set: Shutdown_Event()\r");
      _kiosk->Shutdown_Event();
    }

    if(_kiosk->_inletInflection){
      _kiosk->_inletInflection->reset();
    }


    // Clear any information alarms from the last roast
    g_sysMon->event( MsgType::AST, EventID::PreheatTimeout, SysMonResult::Pass , 0 );
    g_sysMon->event( MsgType::AST, EventID::DrumEmpty, SysMonResult::Pass , 0 );
    g_sysMon->event( MsgType::AST, EventID::BeanFrontProbeProfile, SysMonResult::Pass , 0 );
  } 

  if(_kiosk->_drumTempInflection)
  {
    _kiosk->_drumTempInflection->reset();
  };

  if(_kiosk->_testSync){
    _kiosk->_testSync->disable();
  }           
}

// void ST_PREHEAT_StateMachine::mainSubState(){ 
//   if( !_kiosk->beansInCooler() ) { // bean cooler check in place for consecutive roast pipelining 
//           _kiosk->_coolerBlower->setSpeed(Constants::COOLER_BLOWER_PH_PWM(Config::id()));
//   }
//   do
//   {
//     float catTempC {0.0};
//     _kiosk->_tempSensor[TempSensor::TEMP_CAT_SERVO_TC]->getFValue(catTempC);
//     float blowerTempC {0.0};
//     _kiosk->_tempSensor[TempSensor::TEMP_BLWR_INLT]->getFValue(blowerTempC);
//
//     // We need the inletTempC for roast ready
//     // We use the max of the bypass exit vs the inlet temp for control,
//     // needs to be based on inlet
//     float inletTempC {0.0};
//     _kiosk->_tempSensor[TempSensor::TEMP_INLET]->getFValue(inletTempC);
//
//     if(_kiosk->_inletInflection){
//       _kiosk->_inletInflection->update( inletTempC );
//     }
//
//     if(!_kiosk->beansInCooler() && Constants::beanExitRepetitiveClose(Config::id()) && ((_kiosk->_stateTick == 3) || (_kiosk->_stateTick == 5))){
//     }
//
//     _kiosk->_preheatTarget = _kiosk->_roaster->preheatTarget() - _kiosk->_preheatOffset;
//
//     // In case the preheat temperature is changed, need to undo _rpastReady and restart the  check
//     if( _kiosk->_preheatTarget != _kiosk->_previousPreheatTarget ){
//       _kiosk->_roastReady =_kiosk->StStageOneReady;
//       _kiosk->_roastReadyCount       = 0;
//       if( not _kiosk->_options->rampPreheatEnable() ){
//         _kiosk->_roastLimiter->setTarget(_kiosk->_preheatTarget );
//       }
//     }
//     _kiosk->_previousPreheatTarget = _kiosk->_preheatTarget;
//
//     if(0 < _kiosk->_heatingTick){
//       _kiosk->_heatingTick++;
//     }
//     
//
//     //-------------------------------------------------------------
//     // if we have not started heating, start heating and cooling as needed
//     if ( 0 == _kiosk->_heatingTick
//        )
//     {
//       // Start heating and signfy with heatingTick
//       _kiosk->phStartHeat();
//
//       _kiosk->_heatingTick++;
//
//       //-------------------------------------------------------------
//       // If we are above the computed starting temp, check to see if we can actively cool, if so
//       // set the _preCooling flag and do what we can to cool the roast chamber
//       if( _kiosk->_roastLimiter->tempC() > (_kiosk->_roaster->preheatTarget() + _kiosk->_drumPositiveMargin) )
//       {
//         _kiosk->phStartCool();
//       }
//     }
//
//     //^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
//
//     if( _kiosk->_preCooling && _kiosk->_roastLimiter->tempC() < (_kiosk->_roaster->preheatTarget() + _kiosk->_drumPositiveMargin) )
//     {
//       _kiosk->phStopCool();
//     }
//
//
//     //-------------------------------------------------------------
//     // preheat ramp control
//     // Initially, the roast set point tracks the control TC to not jump to quickly to a ramp
//     // Once past the initial startup, the steady ramp of the _kiosk->_roastLimiter setpoint occurs
//     if( _kiosk->_options->rampPreheatEnable()
//           && (0 < _kiosk->_heatingTick)
//           && not _kiosk->roastReady()
//           && (_kiosk->_roastLimiter->getTarget() < _kiosk->_preheatTarget)
//       ){
//
//       // If in the initial preheatRampWaitSeconds
//       if(    (_kiosk->_heatingTick < _kiosk->_options->preheatRampWaitSeconds())
//           && (_kiosk->_roastLimiter->tempC() > Units::degFtoC(Constants::rampWaitMinTempF(Config::id())))
//           && not Config::ctlBoard()
//         ){
//         if( _kiosk->_preCoolNeeded ){
//           _kiosk->_roastLimiter->setTarget( _kiosk->_preheatTarget - Units::deltaFtoC(_kiosk->_options->startTempOffsetF()) );
//         }else{
//           // if in the beginning of a cold start to preheat
//           if(   (_kiosk->_roastLimiter->tempC() < (_kiosk->_preheatTarget - Units::deltaFtoC( 30 )))
//           ){
//              if(_kiosk->_roastLimiter->tempC() > _kiosk->_roastLimiter->getTarget()){
//               // not too close to the end and drum hotter than our target, match it
//               _kiosk->_roastLimiter->setTarget( _kiosk->_roastLimiter->tempC() );
//              }
//           }
//           if(_kiosk->_roastLimiter->tempC() < _kiosk->_roastLimiter->getTarget()){
//             _kiosk->_roastLimiter->setTarget( _kiosk->_roastLimiter->tempC() );
//           }
//         }
//       }else{
//         // Once past the beginning
//         _kiosk->_roastLimiter->setTarget( _kiosk->_roastLimiter->getTarget() + Constants::rampPreheatRateOfRiseCperSecond( Config::id() ) );
//       }
//     }
//     //^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
//     // Update the main blower speed and bypass position each second
//
//     // Constant used to hold bypass off once we've reached stage three roast ready
//     bool const HoldBypassOffDuringStageThree    {true && Config::pyraHW() };
//
//     if( 0 < _kiosk->_heatingTick
//         && _kiosk->_heatingTick % Constants::VFDctlUpdateSeconds(Config::id()) == 0
//       )
//     {
//       int roastPWM = _kiosk->_roastLimiter->getPwmPct();
//
//       if( not _kiosk->doMainBlowerTest() ) {
//         int speed = _kiosk->_options->PH_VFD_MAX_FREQ(Config::id());
//         _kiosk->_mainBlower->setSpeed(speed, false);
//
//         if( _kiosk->_preCooling ){
//           _kiosk->_bypass->goToPosition( _kiosk->_bypass->openPos() );
//         }else if( 
//             _kiosk->StStageTwoReady == _kiosk->_roastReady
//             && not Config::pyra()
//             ){
//           _kiosk->_bypass->goToPosition( _kiosk->_bypass->closedPos() );
//         }else if( 
//             Constants::useBypassForPreheat(Config::id()) 
//             && _kiosk->_stateTick > 5
//             && not _kiosk->_bypass->debugMode()
//             )
//         {
//           if( Constants::useOnOffBypass(Config::id()) )
//           {
//             if( not (HoldBypassOffDuringStageThree && _kiosk->StStageThreeReady == _kiosk->_roastReady) )
//             {
//               // At this writing, only pyra EVT/DVT1 do this
//               if( _kiosk->_bypass->isClosed() && _kiosk->_roastLimiter->tempC() > (_kiosk->_preheatTarget + Units::deltaFtoC(0)) )
//               {
//                 _kiosk->_bypass->goToPosition( _kiosk->_bypass->openPos() );
//               }
//               else if( not _kiosk->_bypass->isClosed() && _kiosk->_roastLimiter->tempC() < (_kiosk->_preheatTarget - Units::deltaFtoC(0)) )
//               {
//                 _kiosk->_bypass->goToPosition( _kiosk->_bypass->closedPos() );
//               }
//             }
//           }
//           else
//           {
//             int bypassPosition = Units::min( _kiosk->_bypass->openPos() - roastPWM, _kiosk->_bypass->openPos() );
//             _kiosk->_bypass->goToPosition( bypassPosition );
//           }
//         }
//       }
//     }
//     //-------------------------------------------------------------
//     // Do the regular preheat polled functions (once we've moved to actively preheat
//     // with no cooling
//
//     //--------------------------------------
//     // Use a new, simpler, method to set the auxtgt setpoint. In this case it's just
//     // a simple delta form the roast end temp capped to a max temp value.
//     if(_kiosk->_finalRoastTemp 
//         && !Constants::roastLimiterControlsAuxTgt(Config::id())
//         )
//     {
//
//       // 20221121 update: Having _auxTargetTempC a state variable is a problem because it is a second
//       // and sometimes wrong source of the truth. Eliminating it and switching to only using the
//       // target temp kept in the PID
//       // Get the auxtgt setpoint as a simple delta of the final roast temp.
//       float auxTargetTempC = _kiosk->_finalRoastTemp + Units::deltaFtoC( Constants::tempDeltaAuxF(Config::id()) );
//
//       // no need to clamp at max, setMaxTarget above handles that
//       // Only make sure we don't go below the min
//       if( Units::degFtoC(Constants::tempMaxAuxMinF(Config::id())) >= auxTargetTempC ) {
//         auxTargetTempC = Units::degFtoC(Constants::tempMaxAuxMinF(Config::id()));
//       }
//      // Set the inlet and freeze the target
//       _kiosk->_inletPID->targetControl(TargetMode::Frozen, auxTargetTempC);
//       if(_kiosk->LogInletSettings & _kiosk->_testMode )
//       {
//         g_sysMon->printf( MsgType::INFO, "2-InletPID->targetControl(TargetMode::Frozen, %5.1fF)\r",
//           Units::fDegCtoF(auxTargetTempC) );
//       }
//     }
//     //--------------------------------------
//
//     if( 0 < _kiosk->_heatingTick
//         && not _kiosk->_preCooling
//       )
//     {
//       //-----------------------
//       //^^^^^^^^^^^^^^^^^^^^^^^
//
//       // Turn off the feed forward for preheat  (Would require roaster support of the ramp, not yet...)
//       _kiosk->_roastLimiter->kFeedForward( 0 );
//
//       float roastCriteriaTempC  = 0.0; //Roast Target Temperature, either drum or bean probe
//       float roastTempC      = 0.0;
//       TempSensor::Error tcError = 
//         _kiosk->_roastTempSensor->getFValue(roastTempC);
//     
//       roastCriteriaTempC = _kiosk->_roastLimiter->tempC();
//
//       {
//         // Pyra roast ready
//
//         _kiosk->_inletPID->setMaxTemp( Units::degFtoC( Constants::tempPreheatMaxAirDefaultF(Config::id()) ));
//         if( _kiosk->LogInletSettings & _kiosk->_testMode )
//         {
//           g_sysMon->printf( MsgType::INFO, "3-InletPID->setMaxTemp( Units::degFtoC(%d)\r", Constants::tempPreheatMaxAirDefaultF(Config::id()) );
//         }
//
//         if(_kiosk->_drumTempInflection){
//           _kiosk->_drumTempInflection->update( roastCriteriaTempC );
//         }
//
//         switch(_kiosk->_roastReady)
//         {
//           case Kiosk::StStageOneReady:
//             if(
//                 roastCriteriaTempC > _kiosk->_preheatTarget
//                 && _kiosk->_drumTempInflection->peak()
//               )
//             {
//               _kiosk->_roastReady = _kiosk->StStageTwoReady;
//               _kiosk->_stageTwoTick = 0;
//             }
//             break;
//
//           case Kiosk::StStageTwoReady:
//             if( roastCriteriaTempC < _kiosk->_preheatTarget
//                 || _kiosk->_stageTwoTick > 180)
//             {
//               _kiosk->_roastReady = _kiosk->StStageThreeReady;
//
//               if( HoldBypassOffDuringStageThree )
//               {
//                 _kiosk->_bypass->goToPosition( _kiosk->_bypass->closedPos() );
//               }
//             }
//             _kiosk->_stageTwoTick++;
//             break;
//
//           case Kiosk::StStageThreeReady:
//             if(
//                 ( Units::within
//                   (
//                     roastCriteriaTempC, 
//                     _kiosk->_preheatTarget - Units::deltaFtoC(5),
//                     _kiosk->_preheatTarget + Units::deltaFtoC(5)
//                   )
//                   && _kiosk->_inletPID->tempC() > _kiosk->_inletPID->getTarget()
//                 )
//                 || roastCriteriaTempC > (_kiosk->_preheatTarget + Units::deltaFtoC(5))
//               )
//             {
//               _kiosk->_roastReady = _kiosk->StRoastReady;
//               _kiosk->roastReadyCommon();
//               break;
//             }
//
//           default:
//             break;
//         }
//       }
//       //^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
//     }
//
//     //Update preheat interlocks
//     _kiosk->ASTpreheat();
//
//     // See if we are ready to roast and have all other conditions
//     if( _kiosk->roastReady() 
//       &&  _kiosk->_roastRequestPending
//       && not g_sysMon->isRoasterInCriticalFailure( EventSeverity::RoastBlocked, false ) 
//       )
//     {
//       _kiosk->_roastDrumBusy = true;
//       _kiosk->_displayMaxDeltaT();
//       // Must correct the TC _before_ we get to the roast state
//       _kiosk->_roastLimiter->setTempSensor( _kiosk->_roastTempSensor );
//       _kiosk->phDone();
//
//       _kiosk->Roast_Event();
//       break;
//       
//     }
//       //^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
//     //^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
//   } while(false);
// }
