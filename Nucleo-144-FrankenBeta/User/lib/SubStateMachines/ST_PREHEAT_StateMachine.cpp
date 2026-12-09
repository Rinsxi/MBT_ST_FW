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
      _kiosk->_airController->setMaxDutyCycle(Constants::airControllerPreheatMaxDutyCycle(Config::id()));
      /*
        The inlet PID output is the air controller setpoint. Its max target
        bounds that output so the PID anti-windup applies.
      */
      _kiosk->_inletPID->setMaxTarget(Units::degFtoC( Constants::tempMaxInletF(Config::id())));

      //close and then open bypass in order to ensure position without too much overstepping
      _kiosk->_bypass->goToPosition(_kiosk->_bypass->closedPos());  

      _kiosk->_beanLoad->execOK(BeanGate::CLOSE);
      _kiosk->_beanDrop->execOK(BeanGate::CLOSE);

      // Pulse PC5 low for at least 1s on preheat entry.
      if( _kiosk->_highVoltage )
      {
        _kiosk->_highVoltage->pulsePreheatTrigger();
      }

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
          
          this->entrySubState();
          _kiosk->_mainBlower->setSpeed(Constants::PH_MAIN_BLOWER_SPEED(Config::id()), false);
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

          if( _kiosk->_roaster->roastCurveValid() )
          {
            g_sysMon->event( MsgType::AST, EventID::RoastCurve, false, 0 );
          }
          else
          {
            g_sysMon->printf("Preheat: starting without roast curve, generic timeout %d min\r",
                Constants::genericPreheatTimeout_s(Config::id()) / 60);
          }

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
          _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::ROAST_CURVE_RECEIVED);
          break;

        default:
          // Heat immediately. A roast curve can still arrive later and
          // update setpoints; roast stays blocked until the curve is valid.
          _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::ROAST_CURVE_RECEIVED);
          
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
    {
      // First respond to events
      switch(internal_event)
      {
        case ST_PREHEAT_internalEventManager::Event::DRUM_ABOVE_SETPOINT:
        { // RFW-846 always flip bypass and wait for bypExit
          // else open bypass and go to heat inlet
          nextState = State::HEATING_INLET;
          break;
        } 
        case ST_PREHEAT_internalEventManager::Event::TICK:
        {
          if (_kiosk->_heaterBypassStepperGate == nullptr ||
              (_kiosk->_heaterBypassStepperGate->getState() != StepperGate::GateState::CLOSING ))
          {
            _kiosk->_bypass->goToPosition(_kiosk->_bypass->openPos());  
          }
          // place event checkers here, means we only check for new events whe not processing one
          // check drum temp and inlet temp
          // if drumtemp reaches setpoint emit drum_above_setpoint 
          if (_kiosk->_roastLimiter->tempC() > _kiosk->_roaster->preheatTarget())
          {
             _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::DRUM_ABOVE_SETPOINT);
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
    case State::HEATING_INLET:
    {
      if(_stateEntry)
      {
        _kiosk->_bypass->goToPosition(_kiosk->_bypass->closedPos());
        _internalTimer4.init(600 * 1000 * millisecond, ST_PREHEAT_internalEventManager::Event::INLET_HEATING_TIMEOUT, curTime);
        _internalTimer5.init(60 * 1000 * millisecond, ST_PREHEAT_internalEventManager::Event::BYPASS_MOVEMENT_COMPLETE, curTime);
      }

     // check drum temp and inlet temp
     // close bypass ?
      switch(internal_event)
      {
        case ST_PREHEAT_internalEventManager::Event::BYPASS_MOVEMENT_COMPLETE:
        {
          //check bypassExit to Inlet Delta
          _bypassMovementComplete = true;
          AST_bypass(0);
          break;
        }
        case ST_PREHEAT_internalEventManager::Event::INLET_ABOVE_SETPOINT:
        {
          // either achieve inlet target or timeout and enter roast_ready
          // _kiosk->_bypass->goToPosition(_kiosk->_bypass->closedPos());  
          nextState = State::ROAST_READY;
          //Set the _stateTickAtRoastReady with current tick to calculate the preheat timeout
          _kiosk->_stateTickAtRoastReady    = _kiosk->_stateTick;
          break;
        }
        case ST_PREHEAT_internalEventManager::Event::TICK:
        {
          float bypassExitC = 0.0f;
          if( _bypassMovementComplete
              && (TempSensor::SUCCESS == _kiosk->_tempSensor[TempSensor::TEMP_BYPASS_EXIT]->getFValue(bypassExitC))
              && (bypassExitC / _kiosk->_inletPID->getTarget() > 0.97f) )
          {
            /* bypass exit within 97% of inlet target (510 F) */
             _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::INLET_ABOVE_SETPOINT);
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
    case State::ROAST_READY:
    {
      if (_stateEntry)
      {
        //check bypassExit to Inlet Delta
        AST_bypass(25);
        _kiosk->_bypass->goToPosition(_kiosk->_bypass->openPos());
        //reset flag
        _bypassMovementComplete = false;
        _mainBlowerSpeedDelayActive = false;
        /* Bypass is open, so the drum inlet is the air the beans will see.
           Drop the bypass-exit sensor and the integrator from that leg. */
        _kiosk->_inletPID->setAltSensor(nullptr);
        _kiosk->_inletPID->clearIntegrator();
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
  switch(internal_event)
  {
    case ST_PREHEAT_internalEventManager::Event::TIMEOUT1:
      _kiosk->logTCretries( true );
      //start heating
      _kiosk->phStartHeat();
      // set roastPWM and mainBLower speed
      {
        if( not _kiosk->doMainBlowerTest() ) 
        {
          _kiosk->_mainBlower->setSpeed(Constants::PH_MAIN_BLOWER_SPEED(Config::id()), false);
        }
      }
      heatStarted = true;
      break;

    case ST_PREHEAT_internalEventManager::Event::TIMEOUT2:
      if( Constants::bypassHwVersion(Config::id()) == Constants::Bypass_v1_TicStepper )
      {
        _kiosk->_bypassStepper->showRegisters();
      }
      break;
      

    case ST_PREHEAT_internalEventManager::Event::TICK:
    {
        
        
        if (heatStarted){ _kiosk->_heatingTick++; };
      //Update preheat interlocks
      _kiosk->ASTpreheat();
      
      //update inletPID and aircontroller setpoint in the event of roast curve changed
      this->updateInletSetpoint( Constants::preheatInletBoostF(Config::id()) );
      
      
      _loggingCounter++;
      if(_loggingCounter >= 10)
      {
        _loggingCounter = 0;
        const char * airPathTag = "INLET";
        float inletTempC = 0.0f;
        float bypassExitTempC = 0.0f;
        if( (TempSensor::SUCCESS == _kiosk->_tempSensor[TempSensor::TEMP_BLWR_INLT]->getFValue(inletTempC))
            && (TempSensor::SUCCESS == _kiosk->_tempSensor[TempSensor::TEMP_BYPASS_EXIT]->getFValue(bypassExitTempC))
            && (bypassExitTempC > inletTempC) )
        {
          airPathTag = "BYPASS EXIT";
        }
        if(_toggleLogging)
        {
          g_sysMon->printf(MsgType::Null, "\r");
        }
        EXTRA_LOG(_toggleLogging, "DRUM: %.2fF, TARGET: %.2fF, %s: %.2fF, TARGET: %.2fF\r",
          Units::fDegCtoF(_kiosk->_roastLimiter->tempC()),
          Units::fDegCtoF(_kiosk->_roaster->preheatTarget()),
          airPathTag,
          Units::fDegCtoF(_kiosk->_inletPID->tempC()),
          Units::fDegCtoF(_kiosk->_inletPID->getTarget() * 0.97f));
        if(_toggleLogging)
        {
          g_sysMon->printf(MsgType::Null, "\r");
        }
      }
      
      break;
    }

    default:

      if( _kiosk->_acVoltage->vInNewMeasurement() )
      {
        _internalEventManager.emitEvent(ST_PREHEAT_internalEventManager::Event::NEW_VIN_MEASUREMENT);
      }

      break;
  }
  
  if (currentState != nextState)
  {
    // just for logging
    HSM_LOG("");
    _stateEntry = true;
  }
  else
  {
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

  /*
    The inlet target is a constant, independent of roast profile. Apply it
    as soon as preheat starts so generic preheat can run without a curve.
  */
  float inletTargetTempC = float(Constants::tempInletTargetC(Config::id()));

  /* setMaxTarget below handles the max, only clamp the min here */
  if( Units::degFtoC(Constants::tempMaxAuxMinF(Config::id())) >= inletTargetTempC ) {
    inletTargetTempC = Units::degFtoC(Constants::tempMaxAuxMinF(Config::id()));
  }
  // set max duty cycle sets the max output which in this case should be the max possible set point for the aircontroller
  _kiosk->_inletPID->setMaxDutyCycle( Units::degFtoC( Constants::tempPreheatMaxAirDefaultF(Config::id()) ));
  _kiosk->_inletPID->setMaxTarget(Units::degFtoC( Constants::tempMaxInletF(Config::id()) + boostTempF ));
  _kiosk->_inletPID->targetControl(TargetMode::Normal, inletTargetTempC);

  float _inletPIDOutput = _kiosk->_inletPID->getOutput();
  _kiosk->_airController->targetControl(TargetMode::Normal, _inletPIDOutput);
  

  // EXTRA_LOG(_toggleLogging, "Inlet PID Output: %f\r", _inletPIDOutput);
  if(_kiosk->LogInletSettings & _kiosk->_testMode )
  {
    g_sysMon->printf( MsgType::INFO, "2-InletPID->targetControl(TargetMode::Frozen, %5.1fF)\r",
      Units::fDegCtoF(inletTargetTempC) );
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

    if( _kiosk->LogInletSettings & _kiosk->_testMode )
    {
      g_sysMon->printf( MsgType::INFO, "1-InletPID->setMaxDutyCycle(%d)\r", Constants::auxMaxPreheatPWM(Config::id()) );
    }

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
    g_sysMon->event( MsgType::AST, EventID::PreheatTimeoutMax, SysMonResult::Pass , 0 );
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
