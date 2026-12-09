// ---------------------------------------------------------------------------
// kioskTask.cpp
//    
// Created: 9/7/2016
// ---------------------------------------------------------------------------

/* Includes ------------------------------------------------------------------*/
#include <cstring>
#include <cmath>
#if !defined(__ICCARM__)
#include <unistd.h>  // sbrk()
#endif
// #include "SubStateMachines.h"
#include "Motor-MCT8329a.h"
#include "StateMachineEvent.h"
#include "StepperGate.h"
#include "kiosk.h"
#include "systemMonitor.h"
//include state machines
#include "ST_RESET_StateMachine.h" 
#include "ST_STANDBY_StateMachine.h"
#include "ST_INITIALIZE_StateMachine.h"
#include "ST_READY_StateMachine.h"
#include "ST_PREHEAT_StateMachine.h"
#include "ST_ROAST_StateMachine.h"
#include "ST_COOL_StateMachine.h"
#include "ST_PURGE_StateMachine.h"
// #include "ST_SHUTDOWN_StateMachine.h"
// #include "ST_OFFLINE_StateMachine.h"
// #include "ST_ERROR_StateMachine.h"

#if defined(__ICCARM__)
// IAR ships its own dlmalloc; this is the stats hook the shipping build uses.
extern void __iar_dlmalloc_stats_bwc(size_t *maxSystemBytes, size_t *systemBytes, size_t *usedBytes);
#else
#include <malloc.h>   // GCC / newlib: mallinfo()
#endif

/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/

/* Public functions ----------------------------------------------------------*/
void Kiosk::hbTask()
{
  static bool flag = false;

  // heartbeat
  if (flag) {
    _debugLed->set();
  }
  else {
    _debugLed->reset();
  }
  flag = flag ^ true;
}

void Kiosk::uiTask()
{
}

// #define SM_DEBUG_PIERRE 
void Kiosk::runHSM(uint32_t curTime){


  _nextState = _currentState;

 EventManager::Event event = this->MainEventManager.getEvent();
  if(event != EventManager::Event::NO_EVENT && event != EventManager::Event::STATE_TICK){
    g_sysMon->printf("External event triggered, %s \r",EventManager::_eventStr[static_cast<uint8_t>(event)]);
  }



  // g_sysMon->printf("precheck ST:");
  // g_sysMon->printf(strStates[_currentState]);
  // g_sysMon->printf("\r");
  // 
  switch(_currentState){
    case Kiosk::ST_RESET:
      this->_ST_Reset->run(event, curTime);
      switch(event){
        case EventManager::Event::TRANSITION_STANDBY:   _nextState = Kiosk::ST_STANDBY;    break;
        case EventManager::Event::TRANSITION_INIT:      _nextState = Kiosk::ST_INITIALIZE; break;
        default:  break;
      }
      //execute exit behaviors
      if (_nextState != _currentState){
         this->_ST_Reset->run(EventManager::Event::STATE_FINISHED, curTime);
         // Standby_Transition();
      }
      break;

    case Kiosk::ST_STANDBY:
      this->_ST_Standby->run(event, curTime);
      switch(event){
        //events that trigger exit
        case EventManager::Event::TRANSITION_RESET:     _nextState = Kiosk::ST_RESET;      break;
        case EventManager::Event::TRANSITION_INIT:      _nextState = Kiosk::ST_INITIALIZE; break;
        case EventManager::Event::TRANSITION_SHUTDOWN:  
          this->shutdownRoast();
          _nextState = Kiosk::ST_INITIALIZE;
          break;
        default:
          break;
      }
      //execute exit behaviors
      if (_nextState != _currentState){
        this->_ST_Standby->run(EventManager::Event::STATE_FINISHED, curTime);
      }
      break;

    case Kiosk::ST_INITIALIZE:
      this->_ST_Initialize->run(event, curTime);
      switch(event){
        case EventManager::Event::TRANSITION_SHUTDOWN:   _nextState = Kiosk::ST_RESET;    break;
        case EventManager::Event::TRANSITION_STANDBY:   _nextState = Kiosk::ST_STANDBY;    break;
        case EventManager::Event::TRANSITION_OFFLINE:
          _temperatureControlOff();
          // Carry the bean slide position into ready.
          _preserveBeanSlide = true;
          _nextState = Kiosk::ST_READY;
          break;
        case EventManager::Event::TRANSITION_ERROR:     _nextState = Kiosk::ST_ERROR;      break;
        default: break;
      }
      if (_nextState != _currentState){
         this->_ST_Initialize->run(EventManager::Event::STATE_FINISHED, curTime);
      }

      break;

    case Kiosk::ST_READY:
      this->_ST_Ready->run(event, curTime);
      switch(event){
        case EventManager::Event::TRANSITION_STANDBY:   _nextState = Kiosk::ST_STANDBY;    break;
        case EventManager::Event::TRANSITION_OFFLINE:
          _temperatureControlOff();
          //no transition, remain in ready
          break;
        case EventManager::Event::TRANSITION_PREHEAT:   _nextState = Kiosk::ST_PREHEAT;    break;
        case EventManager::Event::TRANSITION_COOL:      _nextState = Kiosk::ST_COOL;       break;
        case EventManager::Event::TRANSITION_SHUTDOWN:
          this->setIdleConditions();
          this->shutdownRoast();
          // no state transition, run shutdown and remain in ready
          break;

        case EventManager::Event::TRANSITION_PURGE:     _nextState = Kiosk::ST_PURGE;      break;
        case EventManager::Event::TRANSITION_ERROR:     _nextState = Kiosk::ST_ERROR;      break;
        default: break;
      }

      if (_nextState != _currentState){
         this->_ST_Ready->run(EventManager::Event::STATE_FINISHED, curTime);
      }

      break;

    case Kiosk::ST_PREHEAT:
      this->_ST_Preheat->run(event, curTime);
      switch(event){
        case EventManager::Event::TRANSITION_ROAST:
        {
          _nextState = Kiosk::ST_ROAST;
          break;
        }
        case EventManager::Event::TRANSITION_PURGE:     
          this->shutdownRoast();
          _nextState = Kiosk::ST_PURGE;
          break;
        case EventManager::Event::TRANSITION_SHUTDOWN:
          this->setIdleConditions();
          this->shutdownRoast();
          _nextState = Kiosk::ST_READY;   
          break;

        case EventManager::Event::TRANSITION_ERROR:     _nextState = Kiosk::ST_ERROR;      break;
        default: break;
      }

      if( _forceRoastEntry )
      {
        this->enterRoastFromPreheat();
        _nextState = Kiosk::ST_ROAST;
      }

      if (_nextState != _currentState){
        this->_ST_Preheat->run(EventManager::Event::STATE_FINISHED, curTime);
      }
      break;


    // Preheat_while_cooling is a combination state
    // the goal is to run the behaviours of preheat and cooling simultaneously
    // entering this state from cooling should bypass the standard cooling state exit behaviors
    // similarly, completing cooling while in this state should trigger transition into preheat 
    // without triggering preheat's exit behaviors.
    case Kiosk::ST_PREHEAT_WHILE_COOLING:
      this->_ST_Preheat->run(event, curTime);
      //note this only works because ST_COOL uses a separate stateTick counter, otherwise it would reset
      this->_ST_Cool->run(event,curTime);

      switch(event){
        // don't allow transition into Roast unless cooling is complete
        // case EventManager::Event::TRANSITION_ROAST:     _nextState = Kiosk::ST_ROAST;      break;
        // case EventManager::Event::TRANSITION_PREHEAT:    _nextState = Kiosk::ST_PREHEAT;   break;
        case EventManager::Event::COOLING_COMPLETE:      _nextState = Kiosk::ST_PREHEAT;   break;
        case EventManager::Event::TRANSITION_SHUTDOWN:

          //shutdown preheat and cooling
          this->setIdleConditions();
          this->shutdownRoast();
          this->coolEnd();
          _nextState = Kiosk::ST_READY;   
          break;
        case EventManager::Event::TRANSITION_COOL:
          // restart cooling, don't stop preheating
          this->coolStart();
          break;
        case EventManager::Event::TRANSITION_ERROR:     _nextState = Kiosk::ST_ERROR;      break;
        default: break;
      }
      
      // Weird transition logic
      if (_nextState != _currentState){
        if( _nextState != Kiosk::ST_PREHEAT ){
          this->_ST_Preheat->run(EventManager::Event::STATE_FINISHED, curTime);
        } 
        else if ( _nextState != Kiosk::ST_COOL ){
          this->_ST_Cool->run(EventManager::Event::STATE_FINISHED, curTime);
        }
      }
      break;


    case Kiosk::ST_ROAST:
      this->_ST_Roast->run(event, curTime);
      switch(event){
        case EventManager::Event::TRANSITION_PREHEAT:   _nextState = Kiosk::ST_PREHEAT;    break;
        case EventManager::Event::TRANSITION_COOL:      _nextState = Kiosk::ST_COOL;       break;
        case EventManager::Event::TRANSITION_ERROR:     _nextState = Kiosk::ST_ERROR;      break;
        default: break;
      }
      if (_nextState != _currentState){
         this->_ST_Roast->run(EventManager::Event::STATE_FINISHED, curTime);
      }
      break;

    case Kiosk::ST_COOL:
      this->_ST_Cool->run(event, curTime);
      switch(event){
        case EventManager::Event::COOLING_COMPLETE: 
          //follow same path as shutdown, note lack of break
          this->_bluLoader->sendCommand(BluLoader::Commands::EXIT_BEANS_FROM_TRAY);
        case EventManager::Event::TRANSITION_SHUTDOWN: 
          this->coolEnd();
          this->setIdleConditions();
          this->shutdownRoast();
          _nextState = Kiosk::ST_READY;   
          break;

        case EventManager::Event::TRANSITION_ERROR:     _nextState = Kiosk::ST_ERROR;      break;
        case EventManager::Event::TRANSITION_COOL:
          // this hack of using a self transition event to trigger something is not great
          // this behavior is migrated over from the old system 
          // this allows the system to restart active cooling 
          this->coolStart();
          break;
        case EventManager::Event::TRANSITION_PREHEAT:
          if( _enableBackToBackRoasts ){
            _nextState = Kiosk::ST_PREHEAT_WHILE_COOLING;
          }
          break;
        default: break;
      }

      if (_nextState != _currentState){
        // skip exit behaviors if transitioning to combo state
        if ( _nextState != Kiosk::ST_PREHEAT_WHILE_COOLING ){
          this->_ST_Cool->run(EventManager::Event::STATE_FINISHED, curTime);
        }
      }
      break;

    case Kiosk::ST_PURGE:
      this->_ST_Purge->run(event, curTime);
      switch(event){
        case EventManager::Event::TRANSITION_STANDBY:   _nextState = Kiosk::ST_STANDBY;    break;
        case EventManager::Event::TRANSITION_COOL:      _nextState = Kiosk::ST_COOL;       break;
        case EventManager::Event::BEANS_PURGED_FROM_DRUM:
        case EventManager::Event::TRANSITION_SHUTDOWN:
          this->setIdleConditions();
          this->shutdownRoast();
          _nextState = Kiosk::ST_READY;
          break;
        case EventManager::Event::TRANSITION_ERROR:     _nextState = Kiosk::ST_ERROR;      break;
        default: break;
      }

      if (_nextState != _currentState){
         this->_ST_Purge->run(EventManager::Event::STATE_FINISHED, curTime);
      }

      break;

    case Kiosk::ST_ERROR:
      //this->_ST_Error->run(event, curTime);
      switch(event){
        default: break;
      }
      if (_nextState != _currentState){
         // this->_ST_Error->run(EventManager::Event::STATE_FINISHED, curTime);
      }
      break;   

    default:
      break;
  }
  // Process events that are not state dependent
  switch(event){ 
    case EventManager::Event::BLU_HOPPER_LOADED:
      this->_beanLoad->beansConfirmedInHopper(true);
      g_sysMon->event( MsgType::AST, EventID::BluLoadFailure, false,  0 );
      break;
    case EventManager::Event::BLU_LOAD_FAILED:
      this->_beanLoad->setBeanHopperStatusUnknown(true);
      g_sysMon->event( MsgType::AST, EventID::BluLoadFailure, true,  0 );
      break;
    case EventManager::Event::BLU_LOAD_INTERRUPTED:
      this->_beanLoad->setBeanHopperStatusUnknown(true);
      break;
    case EventManager::Event::BLU_COOLING_TRAY_EXIT:
      this->_tray->empty();
      break;
    case EventManager::Event::STATE_TICK:
      ASTbldcDrivers();
      _stateTick++;
      break;
    default: 
      break;
  }
  if(_currentState != _nextState){
    g_sysMon->printf("State Transition: ");
    g_sysMon->printf(strStates[_currentState]);
    g_sysMon->printf(" to ");
    g_sysMon->printf(strStates[_nextState]);
    g_sysMon->printf("\r");
  }
  _currentState = _nextState;

  // state ticks are needed for the system awareness of old state machine logic 
  // hope to eventually not have the need
  // to account for runHSM being callled in every iteration of the event loop
  // functions that used to rely on the polled consistency of the state machine 
  // go here where they will trigger every time stateTick is incremented
  static uint32_t lastTime = 0; 
  const uint32_t millisecond = 1000;
  if (curTime - lastTime > 1000 * millisecond)
  {
    lastTime = curTime;
    // _stateTick++;
    MainEventManager.emitEvent(EventManager::Event::STATE_TICK);
    // ASTbypassTemperature();
    ASTFrontTempSensor();
    ASTbeanLocation();
    ASTmaintenance();
  }
}

void Kiosk::shutdownRoast(){ 
  _temperatureControlOff();
  _roaster->invalidateProfile();


  // handle these cases inside the exits for the aforementioned states
  // if(not _enableBackToBackRoasts){
  //   switch(_previousState){
  //     case ST_COOL:
  //       this->coolEnd();
  //       this->setIdleConditions();
  //       break;
  //
  //     case ST_PREHEAT:
  //     case ST_READY:
  //       this->setIdleConditions();
  //       break;
  //
  //     default:
  //       break;
  //   }
  // }

  _heater->setHeaterState(Heater::HeaterState::Off);
  _displayMaxDeltaT();

  // Print out roaster ID if present
  if (_roastID[0]){
    g_sysMon->printf("End of Roast ID = %s\r", _roastID);

    // Reset
    _roastID[0] = {'\0'};
  }

  // Clear any level 30 alarms that may have caused a shutdown
  g_sysMon->clearEvent(EventID::Hopper);
  g_sysMon->clearEvent(EventID::BeanConfirmation);

  //old offline state conditions
  if( _enableBackToBackRoasts ){
    // hang out as long as we are still dropping the out of the drum
    if( !roastDrumInUse() ){
      // In case this is a shutdown from preheat and drum is not in use
      // kill the drum agitator
      _drumAgitator->setState( Motor::Off );
      _mainBlower->setSpeed(Constants::VFD_FREQ_READY(Config::id()), true);
    }
  }
}

void Kiosk::StInitializeEntryState(){

  g_sysMon->event( MsgType::AST, EventID::BoardRev, not Config::sr1Bd(), int( Config::boardRev() ) );
  
  // turn everything off/stop !
  _temperatureControlOff();
  // _mainBlower->setState( Motor::Off, false);
  _hostCmdParser->clear();
  _highVoltage->state(HighVoltage::MotorPower);

  _beanLoad->execOK(BeanGate::INIT);
  _beanDrop->execOK(BeanGate::INIT);

  // Turn off the drum agitator
  _drumAgitator->setState( Motor::Off );

  // Ensure the bean load mechanism is closed
  _beanLoad->execOK(BeanGate::CLOSE);

  if ( Config::sr1Bd() ){
    // _bluCoolingTrayStepperGate->execOK(BluCoolingTray::INIT);
    // _bluCoolingTrayStepperGate->runStateMachine();
    // _bluCoolingTrayStepperGate->goToHomePosition();
    
    // ensure bypass starts in known position
    if ( _heaterBypassStepperGate != nullptr ){
      if ( _heaterBypassStepperGate->getState() == StepperGate::GateState::UNKNOWN ){
        _heaterBypassStepperGate->execOK(StepperGate::CLOSE);
      }
      else{
        _heaterBypassStepperGate->execOK(StepperGate::OPEN);
      }
    }

  }
};

void Kiosk::StInitializeMainTick(){
  switch(_stateTick){

      case 1:
        g_sysMon->printf("Expected Thermocouple Assignments:\r");

        if( not Config::ctlBoard() ){
          for( int i = 0; i < TempSensor::NUM_TEMP_INPUTS; i++){
            uint8_t device, channel;
            Adam::deviceChannel(uint8_t(i), device, channel);
            const char *strName = _tempSensor[TempSensor::Name(i)]->tcString();
            g_sysMon->printf("%d:%-d: %s\r", device, channel, strName + strspn(strName, " ") );
          }
        }else{
          for( int i = 0; i < TempSensor::SIZE_TEMP_ARRAY; i++){
            if( _tempSensor[TempSensor::Name(i)]->tcExists() )
            {
              const char *strName = _tempSensor[TempSensor::Name(i)]->tcString();
              int id {0}, version {0};
              _tempSensor[TempSensor::Name(i)]->idVersion(id, version),
              g_sysMon->printf("%02d %s %s (0x%04x): %s\r", 
                  i, 
                  _tempSensor[TempSensor::Name(i)]->busName(),
                  _tempSensor[TempSensor::Name(i)]->tcName(),
                  id << 8 | version,
                  strName + strspn(strName, " ")
                  );
            }
          }
        }
        break;

      case 2:
        {
          int32_t maxErrs {0};
          _nvStore->read( NvStore::Int_tcConsecutiveErrors, maxErrs );
          g_sysMon->printf("Thermocouple maximum open circuit Errors: %d\r", maxErrs );
        }
        break;

      case 3:

        g_sysMon->printf("RCC->CSR(cache) = %08x\r", _rccCsrCache );
        break;

      case 1+5:
        initializeMotorPower();
        break;

      default:
        break;
  }

  if (  (_stateTick >= (1+16))
    ){
      _osInitialize = true;
      setIdleConditions(false);
      Offline_Event();
  }
}
void Kiosk::StReadyEntryState(){
        _temperatureControlOff();
        // Log heap usage
        {
#if defined(__ICCARM__)
          size_t maxSystemBytes = 0;
          size_t systemBytes = 0;
          size_t usedBytes = 0;
          __iar_dlmalloc_stats_bwc(&maxSystemBytes, &systemBytes, &usedBytes);
           g_sysMon->printf("Heap usage: maxSystemBytes=%lu  systemBytes=%lu  usedBytes=%lu\r",maxSystemBytes, systemBytes, usedBytes);
#else
          struct mallinfo mi = mallinfo();
          size_t systemBytes = (size_t)mi.arena;
          size_t usedBytes   = (size_t)mi.uordblks;
          g_sysMon->printf("Heap usage: systemBytes=%lu  usedBytes=%lu\r", systemBytes, usedBytes);
#endif
        }
        // Turn off v2 contactor for heater power
        _heater->setHeaterState(Heater::HeaterState::Off);

        //
        // prep of mechanisms is done before reaching ready, only initialize the state vars
        //  and PIDs
        //
        _airController->setEnable(true);
        logVersion();

        // Initialize entering ready since preflight occurs during ready, before we get to preheat
        // Note this does nothing visible to kioskTask if requireBeanConfirmation() not true
        // Per RFW-108 additional input on 10/26/2021, remove clearing this when entering ready
        //_beanLoad->beansConfirmedInHopper( false );

        {
          int32_t data;
          NvError nvErr = _nvStore->read( NvStore::Int_testRegister, data );
          if( NvError::Success == nvErr ){
            g_sysMon->printf( "NvStore read = %d\r", data );
          }else{
            g_sysMon->printf( "NvStore NvError = %d\r", nvErr );
          }
        }

        _roastDirectToPreheat = false;
        // Change roaster Servo sensor to drum bottom
        if( Constants::useFofDrumAndFront(Config::id()) ){
          _roastLimiter->setCoefficients(_preheatCoefficients[0], _preheatCoefficients[1]);
          _roastLimiter->setTempSensor(_tempSensor[TempSensor::TEMP_DRUM_SKIN_BOTTOM], _tempSensor[TempSensor::TEMP_FRONT_BEAN_PROBE]);
        }else{
          _roastLimiter->setTempSensor(_tempSensor[TempSensor::TEMP_DRUM_SKIN_BOTTOM]);
        }

        //Currently failure of post2 and post3 trigger same action.
        _selfTest->post(SelfTest::Post2);
        _selfTest->post(SelfTest::Post3);

        if( _options->astEnable() ){
          // Enable AST
          g_sysMon->printf("Enabling AST\r");
          g_sysMon->msgTypeEnable(MsgType::AST, true);
        }else{
          g_sysMon->printf("Disabling AST\r");
        }

}



void Kiosk::StReadyMainTick(){
      //Check status of the BISTs, if any running.
      _selfTest->pollTaskSelfTest();

      if( _testMode & FlashRegTimer ){
        if( 0 == (_stateTick % 2) ){
          int32_t data1, data2;
          _nvStore->read( NvStore::Int_testRegister, data1 );
          NvError nvErr = _nvStore->write( NvStore::Int_testRegister, static_cast<int32_t>(_stateTick), true );
          _nvStore->read( NvStore::Int_testRegister, data2 );
          g_sysMon->printf("NvStore write returned %d, read = %d, %d\r", nvErr, data1, data2 );
        }
      }

      if (!_fwDebug && (0 != (_testMode & TestMode::SetFwDebug)) ){
        _fwDebug = true;
        g_sysMon->printf("--> Debug enabled\r");
      }

      // float bnCoolerReadyC;
      // _tempSensor[TempSensor::TEMP_BEAN_COOLER]->getFValue(bnCoolerReadyC);
      //
      // if(100 < Units::fDegCtoF(bnCoolerReadyC)){
      //   _coolerBlower->setState(Motor::Fast);
      // }
      // else{
      //   _coolerBlower->setState(Motor::Off, false);
      // }

}

void Kiosk::enterRoastFromPreheat(){
  g_sysMon->printf("Entering roast now\r");

  /* OPEN while the gate is CLOSING only reverses that move. Clear CLOSING so the bypass opens fully. */
  if( _heaterBypassStepperGate
      && _heaterBypassStepperGate->getState() == StepperGate::GateState::CLOSING )
  {
    _heaterBypassStepperGate->setState(StepperGate::GateState::UNKNOWN);
  }
  _bypass->goToPosition(_bypass->openPos());
  _inletPID->setAltSensor(nullptr);
  _inletPID->clearIntegrator();
  _inletPID->setEnable(true);
  _airController->targetControl(TargetMode::Normal, _inletPID->getOutput());
  _heater->setHeaterState(Heater::HeaterState::On);

  _roastDrumBusy = true;
  _displayMaxDeltaT();
  _roastLimiter->setTempSensor(_roastTempSensor);
  phDone();
}

void Kiosk::StRoastEntryState(){
     logVersion();
        // Restore the default Mixer max temperature since we set different
        // values during preheat
        _roastLimiter->setMaxDutyCycle(Constants::mainBlowerMaxRoastBeanLoadPWM(Config::id()));

        _roastLimiter->setMinDutyCycle(Constants::mainBlowerMinRoastPWM(Config::id()));

        _airController->setMaxDutyCycle(Constants::airControllerRoastMaxDutyCycle(Config::id()));

        _roastLimiter->setMaxTarget(_roastLimiter->getMaxDefaultTemp() );
        _roastLimiter->outOffset(0);
        _roastLimiter->clear();

        // And the roast heater temperature sensor back to default
        _roastLimiter->setTempSensor( _roastTempSensor );

        _coolerBlower->setSpeed(Constants::COOLER_BLOWER_ROAST_PWM(Config::id()));

        _beanDrop->roastDuration(0);


        // At beginning of roast, shutdown the roaster servo until we hit the bottom and start back up
        _roastCurveInitialFalling = true;
        _beanFrChargeTempC = _roastLimiter->tempC();

        // For non-bypass use, null the AltSensor for aux
        _inletPID->setAltSensor( nullptr );

        _finalRoastTemp = _roaster->finalTempC();
        _finalRoastError = 0;
        _roastLimiter->setFinalRoastTemp(_finalRoastTemp);

        g_sysMon->printf("computedCatMaxTemp = %3dF\r", Units::degCtoF(_computedCatMaxTempC) );

        _statsDrop->reset();
        _statsRoast->reset();
        _statsBlowerEffort->reset();

        // _roastSetPointIsPreheat = Constants::newScrubberDuct(Config::id());

        _inletPID->setMaxTemp( Units::degFtoC( Constants::tempRoastMaxAirDefaultF(Config::id()) ));
        if( LogInletSettings & _testMode )
        {
          g_sysMon->printf( MsgType::INFO, "4-InletPID->setMaxTemp( Units::degFtoC(%d)\r", Constants::tempRoastMaxAirDefaultF(Config::id()) );
        }

        // Move beanLoad open to a tick in ST_ROAST polling

        if(_testSync){
          _testSync->enable();
        }

        _drumTempInflection->reset();

        
}

void Kiosk::StRoastMainTick(){
  float beanTemp;
  float roastSetPoint;

  // static int   controlEnableTime = 0;

  beanTemp = _roastLimiter->tempC();
  _drumTempInflection->update( beanTemp );

  // Keep the duration updated in-case the roast is unexpectedly cancelled
  // ex: cancelled by alarm. RFW-419
  _actualRoastDuration = _stateTick;

  // --- Heaters ---

  //
  // Manage bean load
  //
  /* Keep the roast-ready bypass position (open / drum path). Closing it
     for bean load dumps the inlet heat that catch-up just built. */
  if ( 1 == _stateTick && Config::pyraHW() )
  {
    _beanLoadComplete = false;
    if( !(Kiosk::RoasterHotTest & _testMode) )
    {
      _beanLoad->execOK(BeanGate::OPEN);
    }
  }

  if(not _beanLoadComplete && _stateTick > Constants::BEAN_LOAD_OPEN_TIME_S(Config::id()))
  {
    // Issue the cmd to close the bean load lead, hopefully beans are completely dropped
    _beanLoadComplete = true;
    _beanLoad->execOK(BeanGate::CLOSE_UNCONDITIONAL);
  }
  
  _roastLimiter->negativeIerr(true);
  //
  // Get the roast temperature from the roast curve, apply it, and check for turn around
  //
  if (_roaster->roastTemp(_stateTick, roastSetPoint) ) { 
    // latch _roastCurveRising
    if (roastSetPoint > _lastRoastSetPoint) { 
      if(!_roastCurveRising ){
        _roastCurveRising = true; 
        //RFW-845 clear controller for new phase of roast
        // controlEnableTime = _stateTick + 3;
        // _roastLimiter->clear();
        _roastLimiter->clearIntegrator();
        _roastLimiter->setMaxDutyCycle(Constants::mainBlowerMaxRoastPWM(Config::id()));
        _airController->setMaxDutyCycle(Constants::airControllerRoastMaxDutyCycle(Config::id()));
      }
    }
    _lastRoastSetPoint = roastSetPoint;
    _roastLimiter->setTarget( roastSetPoint );

    // As soon as we see the roast curve start up, resume roaster servo
    // RFW-740, keep this block for empty drum detection but trigger main blower activation on roast curve inflection instead of bean temp inflection
    if( _roastCurveInitialFalling && 
      (     ((_stateTick > 10 ) && _drumTempInflection->valley() )
        ||  (( _roastTempSensor->name() == TempSensor::TEMP_DRUM_REAR) && (_stateTick > Constants::timedInitialFallingSeconds(Config::id()) ) )
      )) 
    {

        _beanFrFallingDiffC = _beanFrChargeTempC - beanTemp;
        _beansInDrumConfirmed = (Units::deltaFtoC(Constants::expectedFallingTempDiffF(Config::id()))  <= (_beanFrFallingDiffC));

        _roastCurveInitialFalling = false;
        _drumTempInflection->reset();
        _dropTick = _stateTick;
        _finalRoastTemp = _roaster->finalTempC(_finalRoastTime);

    }
  }
  //
  // Get the roast PWM
  //
  int roastPWM = int(_roastLimiter->getOutput());

  if((_stateTick % Constants::VFDctlUpdateSeconds(Config::id())) == 0) {
    if(not _beanLoadComplete && _mainBlowerStarter->motorRunningAndStable()) {
        // RFW-1031: Set the PWM to BEAN_LOAD_MAIN_BLOWER_PWM if still loading beans. 
        _mainBlower->setSpeed(Constants::BEAN_LOAD_MAIN_BLOWER_PWM(Config::id()), false);
    } else if(_mainBlowerStarter->motorRunningAndStable()) {
        // Use roastPWM after bean load is complete
        _mainBlower->setSpeed(roastPWM, false);
    } else{
        // Do nothing if the motor is not stable
    }
  }

  if(_roastCurveInitialFalling && (_stateTick < (_dropTick + 60))){
    _statsDrop->sample(Stats::variancePercent(roastSetPoint, beanTemp));
  }else{
    _statsRoast->sample(Stats::variancePercent(roastSetPoint, beanTemp));
    _statsBlowerEffort->sample(_roastLimiter->getOutput());
  }

  //
  // Determine if we have a roast complete, if so, log it and go to cool
  //
  {
    bool roastComplete = false;

    bool roastTimeComplete = _roaster->roastDone();
    // Disabled during PID calibration testing - temp overshoot is expected/acceptable for now
    bool roastTempComplete = false;
    // bool roastTempComplete = _terminateRoastOnTemperature
    //                         && not _roastCurveInitialFalling
    //                         && (beanTemp > _finalRoastTemp);

    // Only print completion status once
    if(not _roastSuspended){
      if(_coolRequestPending ){ // early termination requested from user
        g_sysMon->printf("Cool Request Pending");
      } else if (roastTimeComplete) {
        g_sysMon->printf("roast duration");
        _finalRoastError = std::abs(_finalRoastTemp - beanTemp);
        if(_finalRoastError > Constants::maxFinalRoastErrorC(Config::id())){
          if( !(Kiosk::RoasterHotTest & _testMode) ){
            g_sysMon->event( MsgType::AST, EventID::RoastFailedToReachTarget, SysMonResult::Fail );
          }
        }
      } else if (roastTempComplete) {
        g_sysMon->printf("roast temperature");
      }
    }

    roastComplete = _coolRequestPending || roastTimeComplete || roastTempComplete;

    // Check if an empty roast completed before the drumEmpty alarm cancelled it (roastTick<4:00)
    // Hot test roasts with an empty drum on purpose, so suppress the alarm to
    // match ASTbeanLocation()
    if( roastComplete 
        && (not _beansInDrumConfirmed) // no temp drop
        && Constants::drumEmptyAlarmTickS(Config::id()) > _stateTick                                                                                                                                  
        && !(Kiosk::RoasterHotTest & _testMode)
      ){
      g_sysMon->event( MsgType::AST, EventID::DrumEmpty, SysMonResult::Fail ,Units::degCtoF(_beanFrFallingDiffC) );
    }

    // Suspend roast state until it is safe to drop the beans into the tray
    if( roastComplete 
        && g_sysMon->isRoasterInCriticalFailure( EventSeverity::CoolBlocked, false ) 
        && not _roastSuspended ){
        // Safely sustain beans in drum until clear to enter cooling
        passiveCoolDrum();
        g_sysMon->printf(" termination blocked\r");
        _roastSuspended = true;
    }

    // It is now safe to drop the beans into the tray
    if( roastComplete
        && not g_sysMon->isRoasterInCriticalFailure( EventSeverity::CoolBlocked, false )  
        && _roastSuspended )
    {
      _roastSuspended = false;
    }

    if( roastComplete && not _roastSuspended){
      _coolRequestPending = false;
      g_sysMon->printf(" terminated roast\r");
      _mainBlower->setSpeed(Constants::COOL_ENTRY_MAIN_BLOWER_PWM(Config::id()), true);
      if( testModeActive(BatchRoastingTest) ){
        coolStart();
        _roastDirectToPreheat = true;
        Preheat_Event();
      }else{
        _finalRoastTemp = 0.0;
        this->MainEventManager.emitEvent(EventManager::Event::WAITING_FOR_COOLING_TRAY);
        // Cool_Event();
      }
    }
  }

 // Inlet Flow Reversal fault compensation
  // Some roast profiles cause smoke to come out of inlet
  // Compensate by increasing cooler blower speed when beans are hot
  // Only enabled when nvStore Int_FlowReversalCompCoolerBlowerSpeed is non zero 
  // triggered when the front bean temp exceeds 375F
  //
  bool flowReversalCompensationEnabled = _coolerBlower->getFlowReversalCompPwm() > 0;

  if( flowReversalCompensationEnabled ){
    // make sure we're well past drop
    if( _stateTick > 3 * 60 && beanTemp > (_finalRoastTemp - 5) ) {
      _coolerBlower->setState(Motor::FlowReversal); 
    }
    else if ( _stateTick > 3 * 60 && _mainBlower->getSetSpeed() < 750 && beanTemp > Units::degFtoC(390)) {
    // Lower priority condition, 
    // when main blower is under 75% power
    // and when beans are above 370F
      _coolerBlower->setState(Motor::FlowReversal); 
    } 
    else {
      _coolerBlower->setSpeed(Constants::COOLER_BLOWER_ROAST_PWM(Config::id()));
    }
  }
}


void Kiosk::verifyMotorDriverChips(){
  uint32_t settingsCheck32 = 0; 
  int errorCount = 0;

  // confirm settings for main blower and exhaust as well
  if( _mainBlowerBldcDriver != nullptr )
  {
    settingsCheck32 = _mainBlowerBldcDriver->verifySettings();
    if (settingsCheck32 != 0xffffff)
    {  
      _mainBlowerBldcDriver->applySettings();
      settingsCheck32 = _mainBlowerBldcDriver->verifySettings();
      if (settingsCheck32 == 0xffffff){
        _mainBlowerBldcDriver->driver.saveRegistersToEeprom();
      }
      else{
        errorCount++;  
      }
    }
    g_sysMon->printf("mainBlower     verifySettings (expect 0xffffff): 0x%x \r",settingsCheck32); 
  }
  else
  {
    g_sysMon->printf("mainBlower     no driver \r");
  }

  

  if(_coolerBldc){
    // _i2cMultiplexer->selectChannel( I2cMultiplexer::CHANNEL_0 );
    settingsCheck32 = _coolerBldc->verifySettings();
    if (settingsCheck32 != 0xffffff){  
      _coolerBldc->applySettings();
      settingsCheck32 = _coolerBldc->verifySettings();
      if (settingsCheck32 == 0xffffff){
        _coolerBldc->driver.saveRegistersToEeprom();
      }
      else{
        errorCount++;  
      }
    }
    g_sysMon->printf("exhaustBlower1  verifySettings (expect 0xffffff): 0x%x \r",settingsCheck32); 
  }
  if(_coolerBldcTwo){
    // _i2cMultiplexer->selectChannel( I2cMultiplexer::CHANNEL_1 );
    settingsCheck32 = _coolerBldcTwo->verifySettings();
    if (settingsCheck32 != 0xffffff){  
      _coolerBldcTwo->applySettings();
      settingsCheck32 = _coolerBldcTwo->verifySettings();
      if (settingsCheck32 == 0xffffff){
        _coolerBldcTwo->driver.saveRegistersToEeprom();
      }
      else{
        errorCount++;  
      }
    }
    g_sysMon->printf("exhaustBlower2 verifySettings (expect 0xffffff): 0x%x \r",settingsCheck32); 
  }
  // g_sysMon->event( MsgType::AST, EventID::BldcInitializationError , errorCount > 0 ,  0 );


  // defining lamdas to retry writing motor registers in the event that the initial validation fails
  uint16_t settingsCheck16 = 0;

  auto validate8711Stepper = [&]( DRV8711_StepperDriver * motor, uint16_t expectedValue ) {
    int retryCount = 0;
    while( retryCount < 2 ){
      settingsCheck16 = motor->verifySettings();
      if ( settingsCheck16 == expectedValue ){
        return;
      }
      else{
        motor->applySettings();
        retryCount++;
      }
    }
    errorCount++;
    return;
  };

  auto validate8462Stepper = [&]( DRV8462_StepperDriver * motor, uint16_t expectedValue ) {
    int retryCount = 0;
    while( retryCount < 2 ){
      settingsCheck16 = motor->verifySettings();
      if ( settingsCheck16 == expectedValue ){
        return;
      }
      else{
        motor->applySettings();
        retryCount++;
      }
    }
    errorCount++;
    return;
  };
  // for some reason, checking drum agitator settings once causes lots
  // of skipped steps in normal operation. This is an exceedingly
  // strange bug
  // settingsCheck16 = _drumAgitatorDriver->verifySettings();
  // if (settingsCheck16 != 0x1e){  
  //   //retry
  //   _drumAgitatorDriver->applySettings();
  //   settingsCheck16 = _drumAgitatorDriver->verifySettings();
  //   if (settingsCheck16 != 0x1e){ errorCount++; } 
  // }
  if( _drumAgitatorDriver != nullptr )
  {
    validate8711Stepper(_drumAgitatorDriver, 0x1e);
    g_sysMon->printf("drumAgitator   verifySettings (expect 0x1e): 0x%x \r",settingsCheck16);
  }
  else
  {
    g_sysMon->printf("drumAgitator   no driver \r");
  }
  

  // //
  // settingsCheck16 = _heaterBypassMotorDriver->verifySettings(); 
  // if (settingsCheck16 != 0x1fff){ errorCount++; }
  //retry
  if( _heaterBypassMotorDriver != nullptr )
  {
    validate8462Stepper(_heaterBypassMotorDriver, 0x1fff);
    g_sysMon->printf("bypass          verifySettings (expect 0x1fff): 0x%x \r",settingsCheck16);
  }
  else
  {
    g_sysMon->printf("bypass          no driver \r");
  }

  // settingsCheck16 = _beanLoadMotorDriver->verifySettings(); 
  // if (settingsCheck16 != 0x1fff){ errorCount++; }
  if( _beanLoadMotorDriver != nullptr )
  {
    validate8462Stepper(_beanLoadMotorDriver, 0x1fff);
    g_sysMon->printf("bean load       verifySettings (expect 0x1fff): 0x%x \r",settingsCheck16);
  }
  else
  {
    g_sysMon->printf("bean load       no driver \r");
  }

  // settingsCheck16 = _beanSlideMotorDriver->verifySettings(); 
  // if (settingsCheck16 != 0x1fff){ errorCount++; }
  if( _beanSlideMotorDriver != nullptr )
  {
    validate8462Stepper(_beanSlideMotorDriver, 0x1fff);
    g_sysMon->printf("bean slide/exit verifySettings (expect 0x1fff): 0x%x \r",settingsCheck16);
  }
  else
  {
    g_sysMon->printf("bean slide/exit no driver \r");
  }

  // settingsCheck16 = _bluCoolingTrayMotorDriver->verifySettings(); 
  // if (settingsCheck16 != 0x1fff){ errorCount++; }
  if( _bluCoolingTrayMotorDriver != nullptr )
  {
    validate8462Stepper(_bluCoolingTrayMotorDriver, 0x1fff);
    g_sysMon->printf("bluCoolingTray  verifySettings (expect 0x1fff): 0x%x \r",settingsCheck16);
  }
  else
  {
    g_sysMon->printf("bluCoolingTray  no driver \r");
  }

  g_sysMon->printf("%d chips not in expected state \r",errorCount); 

  
}

void Kiosk::statePollTask()
{
  // static uint32_t lastPollTime = 0;
  // const int pollInterval = 1000;

  // _currentState = this->state();


    // state based APIs
  this->doMonitorActionEvents();
  
  // control the system cooling fan based on the current state
  this->controlSystemCoolingFan();

 
// _currentState = _nextState;

// if(curTime - lastPollTime > pollInterval){
//   lastPollTime = curTime;
//
  if (this->state() != _previousState) {
    //***********************************************************************
    // -- executed once per state transition
    //***********************************************************************
    g_sysMon->printf("ST:");
    g_sysMon->printf(strStates[this->state()]);
    g_sysMon->printf("\r");

    // _stateTick              = 0;
    _standbyRequestPending  = false;

    setAutoControl(_autoControl, this->state());

    // switch (_currentState) {
    //
    // }
    _previousState = _currentState;
  }


  //*************************************************************************
  // -- executed periodically (1 sec)
  //*************************************************************************

  // switch (_currentState) {
  //
  // }

  // pass coolTick and actual roast Duration to beanDrop so it knows when 
  // to depend on the beanCoolerTC, RFW-362 & RFW-419
  _beanDrop->coolTick(_coolTickUpS);
  _beanDrop->roastDuration(_actualRoastDuration);

  // _stateTick++;
}

// #include <string.h>
void Kiosk::constructLog(){
  // move these into a separate list
  // _logItemList->add(new Logger<const char*>("Model", Config::modelStr));
  // _logItemList->add(new Logger<const char*>("build", Version::versionShortStr));
  //
  //
  // _logItemList->add(new Logger<const char*>(Version::versionShortStr(), Config::modelStr));
  _logItemList->add(new Logger<const char*>(Version::versionShortStr(),  [&]() -> const char* {return Kiosk::strStates[_currentState];}));
  _logItemList->add(new Logger<const char*>("m:s" ,  [&]() -> const char* {
    static char buffer[16];
    snprintf(buffer, sizeof(buffer), "%u:%02u", (unsigned)(_stateTick/60), (unsigned)(_stateTick%60));
    return buffer; 
  }));
  // _logItemList->add(new Logger<const char*>("FooLogger", []() -> const char* { return "foo"; }));
  for (int i=0; i<TempSensor::NUM_LOG_INPUTS; i++){
    TempSensor::Name name = TempSensor::logList(i);
    _logItemList->add(new Logger<const char*>(_tempSensor[name]->tcString(), [&, name]()-> const char* {
      float temp = 0.0;
      static char buffer[10];
      if (_tempSensor[name]->getFValue(temp) != TempSensor::SUCCESS
          || (temp > Units::degFtoC(1999))) {
            snprintf(buffer, sizeof(buffer), "FAIL");
      } else {
          float tempF = 0.0;
          if ((SUPPRESS_ROAST_CURVE == _logLevel)
              && TempSensor::tcConfidential(name)
              && (ST_ROAST == _currentState)) {
              tempF = 0.0;
          } else {
              tempF = Units::fDegCtoF(temp);
          }
          snprintf(buffer, sizeof(buffer), "%.1f", tempF);
      }
      return buffer;
    }));
  }

  _logItemList->add(new Logger<int>        ("AirSPF",  [&]() -> int         { return Units::degCtoF(_airController->getTarget());} ));
  _logItemList->add(new Logger<int>        ("AirPWM",  [&]() -> int         { return _airHeaterPwm->getDutyCycle();} ));
  _logItemList->add(new Logger<float>      ("BluLbs",  [&]() -> float       { return _bluLoader->getWeight();     } ));
  _logItemList->add(new Logger<const char*>("BluClp",  [&]() -> const char* { return _bluCoolingTrayStepperGate ? (_bluCoolingTrayStepperGate->getBluCoolingTrayPresent()?"P":"N") : "N";}));
  _logItemList->add(new Logger<int>        ("BluTry",  [&]() -> int         { return _bluCoolingTrayStepperGate ? int(_bluCoolingTrayStepperGate->getTrayState())   : -1; } ));
  _logItemList->add(new Logger<int>        ("BluTrRdy",[&]() -> int         { return _bluCoolingTrayStepperGate ? int(_bluCoolingTrayStepperGate->getTrayStatus())  : -1; } ));
  _logItemList->add(new Logger<int>        ("InltSPF" ,[&]() -> int         { return Units::degCtoF(_blowerLimiter->getTarget());} ));
  _logItemList->add(new Logger<int>        ("RstSPF",  [&]() -> int         { return Units::degCtoF(_roastLimiter->getTarget());} ));
  _logItemList->add(new Logger<float>      ("RstErr",  [&]() -> float       { return _roastLimiter->getTarget()-_roastLimiter->tempC(); } ));
  _logItemList->add(new Logger<int>        ("BypPos",  [&]() -> int         { return _bypass->position();     } ));
  _logItemList->add(new Logger<char>       ("Hpr",     [&]() -> char        { return _beanLoad->hopperLoadedStatusChar(); }));
  _logItemList->add(new Logger<char>       ("Ld",      [&]() -> char        { return _beanLoad->statusChar();}));
  _logItemList->add(new Logger<char>       ("Drp",     [&]() -> char        { return _beanDrop->statusChar();}));
  _logItemList->add(new Logger<char>       ("Try",     [&]() -> char        { return _tray->getStatusChar();}));
  _logItemList->add(new Logger<const char*>("Tp",      [&]() -> const char* { return _trayIsPresent ? (_trayIsPresent->logic()?"N":"P") : "N";}));
  _logItemList->add(new Logger<const char*>("Bkt",     [&]() -> const char* { return _bucketIsPresent ? (_bucketIsPresent->logic()?"N":"P") : "N";}));
  _logItemList->add(new Logger<const char*>("Chf",     [&]() -> const char* { return _chaffCanIsPresent ? (_chaffCanIsPresent->logic()?"N":"P") : "N";}));
  _logItemList->add(new Logger<int>        ("MbPct",   [&]() -> int         { return int(_hwPwm[HwPwm::MAIN_BLOWER]->getTarget());} ));
  _logItemList->add(new Logger<int>        ("MbHz",    [&]() -> int         { return _mainBlowerBldcDriver ? 3 * _mainBlowerBldcDriver->getMeasuredSpeed() : 0;} ));
  _logItemList->add(new Logger<int>        ("ExstPct", [&]() -> int         { return _coolerBlower ? _coolerBlower->getSetSpeed() : 0;} ));
  _logItemList->add(new Logger<int>        ("ExstRPM", [&]() -> int         { return _coolerBldc ? 3 * _coolerBldc->getMeasuredSpeed() : 0;} ));
  _logItemList->add(new Logger<int>        ("Exs2RPM", [&]() -> int         { return _coolerBldcTwo ? 3 * _coolerBldcTwo->getMeasuredSpeed() : 0;} ));
  _logItemList->add(new Logger<float>      ("CoolTgt", [&]() -> float       { return _inletPID->getOutput(); } ));
  _logItemList->add(new Logger<float>      ("HtrVrms", [&]() -> float       { return _acVoltage->vIn(); } ));
  _logItemList->add(new Logger<float>      ("HtrIrms", [&]() -> float       { return _acVoltage->acInputCurrent(); } ));
  _logItemList->add(new Logger<int>        ("iF",      [&]() -> int         { return int(_roastCurveInitialFalling) * 99;} ));

  if( LogMotorStatusRegisters & _testMode ){
    MCT8329a_BldcDriver::setLogStatusRegisters();
    _logItemList->add(new Logger<const char*>("MbSt",[&]() -> const char* { 
                                                                                static char buffer[64];
                                                                                MCT8329a_BldcDriver * motor = _mainBlowerBldcDriver;
                                                                                if (!motor) return "N/A";
                                                                                snprintf(buffer, sizeof(buffer), "[0x%lx,%lx,%lx,%lx,%lx]", \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::SYS_STATUS1), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::SYS_STATUS2), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::SYS_STATUS3), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::GATE_DRIVER_FAULT_STATUS),  \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::CONTROLLER_FAULT_STATUS)  \
                                                                                   );
                                                                                return buffer; 
                                                                              } ));
    _logItemList->add(new Logger<const char *>("ExstSt",[&]() -> const char* {   
                                                                                if ( !_coolerBldc ) return "[]";
                                                                                static char buffer[64];
                                                                                MCT8329a_BldcDriver * motor = _coolerBldc;
                                                                                snprintf(buffer, sizeof(buffer), "[0x%lx,%lx,%lx,%lx,%lx]", \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::SYS_STATUS1), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::SYS_STATUS2), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::SYS_STATUS3), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::GATE_DRIVER_FAULT_STATUS),  \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::CONTROLLER_FAULT_STATUS)  \
                                                                                   );
                                                                                return buffer; 
                                                                              } ));
    _logItemList->add(new Logger<const char *>("Exst2St",[&]() -> const char* {   
                                                                                if ( !_coolerBldcTwo ) return "[]";
                                                                                static char buffer[64];
                                                                                MCT8329a_BldcDriver * motor = _coolerBldcTwo;
                                                                                snprintf(buffer, sizeof(buffer), "[0x%lx,%lx,%lx,%lx,%lx]", \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::SYS_STATUS1), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::SYS_STATUS2), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::SYS_STATUS3), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::GATE_DRIVER_FAULT_STATUS), \
                                                                                   motor->getCachedReg(MCT8329aRegAddr::CONTROLLER_FAULT_STATUS)  \
                                                                                   );
                                                                                return buffer; 
                                                                              } ));
  }
  _logItemList->add(new Logger<const char*>("Intlck",  [&]() -> const char* { return _interlock->logMsg();}));
  _logItemList->add(new Logger<const char*>("Alarms",  [&]() -> const char* { 
    static char buffer[64];
    char tempBuff[64];
  //   //Keep the alarms log last because,
  //   //depending of total number of alarms, this could print several 32bits variable.
  //   //Currently number of alarms will fit in 1 32-bits variable.
    snprintf(buffer, sizeof(buffer), "");
    uint32_t eventArray[ int(EventID::NumEventIndex) ];
    g_sysMon->getAlarmConditions(eventArray, int(EventID::NumEventIndex), EventSeverity::AllMask);
  //   // g_sysMon->printf( MsgType::LOG, "\"0x");
    for( int i= int(EventID::NumEventIndex) - 1; i >= 0 ; i--)
    {
      snprintf(tempBuff, sizeof(tempBuff), 
         ( ( int(EventID::NumEventIndex) - 1) == i )
          ? "0x%04lx_%04lx"
          : "_%04lx_%04lx"
        , (eventArray[i] >> 16) & 0xffff
        , eventArray[i] & 0xffff
      );
      strncat(buffer, tempBuff, sizeof(buffer) - strlen(buffer) - 1);
    }
    return buffer;
  }));

}
void Kiosk::stateLogTask()
{
  // _logItemList->printDataJSON();
  // System logs start here
  const unsigned int logLinesPerHeading = 10;
  //
  if( 0 == (_logLineCount % (logLinesPerHeading))){
    g_sysMon->printf( MsgType::INFO, "ActiveAlarms:[");
    for( int i = 0; i < int(EventID::NumEvents); i++){
      if(g_sysMon->isEventFailDetected( EventID(i),  EventSeverity::AllMask )){
        g_sysMon->printf( "{\"Name\":\"%s\"", g_sysMon->getTagEventMsg( EventID(i) ) );
        g_sysMon->printf( ",\"Level\":\"0x%x\"}",   g_sysMon->getEventSeverity(EventID(i)));
      }
    }
    g_sysMon->printf( MsgType::INFO, "]\r");
    logHeapWatermark();
  }

  if( 0 == (_logLineCount % logLinesPerHeading) ){
    // g_sysMon->printf( MsgType::INFO, "Build: %s, Model: %s \r", Version::versionShortStr(), Config::modelStr());
    // _logItemList->printHeader();
    _logItemList->printEvenHeader();
    _logItemList->printOddHeader(Config::modelStr());
  }

  _logItemList->printData();

  _logLineCount++;
}


void Kiosk::_displayMaxDeltaT(){
  g_sysMon->printf( MsgType::LOG, "Deltas:            " );
  for (uint32_t i = 0; i < (sizeof(_maxDeltaT) / sizeof(_maxDeltaT[0]) ); i++ ){
    g_sysMon->printf( "%6.1f ", Units::fDeltaCtoF(_maxDeltaT[i]) );
  }
  g_sysMon->printf("\r");
}


void Kiosk::logVersion(){
  g_sysMon->printf("%s %s", Config::modelStr(), Version::versionStr());
  g_sysMon->printf( ", API version %d", Config::id(), Constants::roasterAPIversion(Config::id()) );
  g_sysMon->printf( ", Serial Number %s", Config::serialNumber());
  g_sysMon->printf( ", board Rev %s", Config::boardRevStr());
  g_sysMon->printf( ", sn\'s empty %d", Config::otpBlocksEmpty() );
  g_sysMon->printf( ", id = 0x%08x, ", Config::id() );
  g_sysMon->printf( ", Series %s=0x%08x", 
      Config::seriesStr( Config::getSERIESfromId( Config::id() )),
      Config::seriesFromID(Config::id())
      ) ;

  g_sysMon->printf( "\r" );

  if( Config::pyraSW() )
  {
    g_sysMon->printf( "Pyra behavior on %s roaster\r", Config::modelStr() );
  }

  g_sysMon->printf( "beanLoadVersionNr = %d, BEAN_LOAD_OPEN_TIME_S = %d\r",
      Constants::beanLoadVersionNr( Config::id() ),
      Constants::BEAN_LOAD_OPEN_TIME_S( Config::id() )
      );

  g_sysMon->printf( "beanDropVersionNr = %d\r",
      Constants::beanDropVersionNr( Config::id() )
      );

}

#if !defined(__ICCARM__)
// Linker-provided symbols (STM32F429ZITX_FLASH.ld): end of .bss (start of heap)
// and the fixed, reserved stack region just below the top of RAM. IAR links
// against stm32f429xx_flash.icf, which defines neither, so this whole
// watermark path is GCC-only.
extern "C" char end;
extern uint32_t _sstack;
#endif

void Kiosk::logHeapWatermark(){
#if defined(__ICCARM__)
  // No-op under IAR. Reporting headroom needs sbrk() and the GCC linker's
  // `end` / `_sstack`, none of which IAR provides. Writing a second real
  // implementation is not worth it for a toolchain being retired -- once IAR
  // is gone this #if branch is deleted and the GCC body is all that remains.
#else
  // _sbrk(0) returns the current heap pointer without allocating; this build's
  // _sbrk has no bounds checking against the stack (RFW GCC migration dropped
  // the IAR-only dlmalloc.c that used to guard this), so this is the only way
  // to see how close the heap has come to colliding with the stack.
  char * const heapPtr   = static_cast<char *>(sbrk(0));
  uint32_t const used     = static_cast<uint32_t>(heapPtr - &end);
  uint32_t const headroom = reinterpret_cast<uint32_t>(&_sstack) - reinterpret_cast<uint32_t>(heapPtr);

  g_sysMon->printf( MsgType::INFO, "Heap: used=%lu B, headroom before stack=%lu B\r", used, headroom );
#endif
}

void Kiosk::printLogHeader(){
  _logItemList->printHeader(); // This prints the log header in one line, comma-separated, Refer the ticket RFW-990
}

void
Kiosk::_temperatureControlOff(){
  // Only init the limiters, they will drive the controllers to the desired state
  _roastLimiter->setTarget(0.0);
  _blowerLimiter->setEnable(false);
  _blowerLimiter->setMinTemp(0.0);
  _blowerLimiter->setEnable(false);
}

void
Kiosk::setIdleConditions(bool closeBeanDrop){
  // 
  // This initializes to idle resources that must not be controlled by beanCool()
  g_sysMon->printf("Kiosk::setIdleConditions()\r");

  // Set Cooler blower to off to match contactor state
  if(_coolerBlower != nullptr){ _coolerBlower->setState(Motor::Idle); }
  if(_drumAgitator != nullptr){ _drumAgitator->setState(Motor::Off); }

  if(_mainBlower != nullptr){ _mainBlower->setState(Motor::On, true, Constants::VFD_FREQ_READY(Config::id()) ); }
  // Close the bean drop. Init passes false so the bean slide stays where it is.
  if(closeBeanDrop && _beanDrop != nullptr){ _beanDrop->execOK(BeanGate::CLOSE); }

  // Set the bean management hardware to closed (load, drop, exit)
  if(_beanLoad != nullptr){ _beanLoad->execOK(BeanGate::CLOSE); }
}

void
Kiosk::logTCretries( bool const clearCount ){
  for( int i = 0; i < TempSensor::NUM_LOG_INPUTS; i++){
    TempSensor::Name sensorIndex = TempSensor::logList(i);
    TempSensor* sensor = _tempSensor[sensorIndex];

    if (sensor != nullptr) {
      const char *strName = sensor->tcString();
      const char *trimmedName = (strName != nullptr) ? (strName + strspn(strName, " ")) : "<null>";
      g_sysMon->printf("%02d %s %s %6d retries: %s\r",
          i,
          sensor->busName(),
          sensor->tcName(),
          sensor->retryCount( clearCount ),
          trimmedName
          );
    } else {
      g_sysMon->printf("%02d <null> <null> %6d retries: <not initialized>\r", i, -1);
    }
  }
  if( clearCount ){
    g_sysMon->printf("TC retry statistics cleared\r");
  }
}

int
Kiosk::heaterPower(){
  return
      ( 6 * int(_airHeaterPwm->getDutyCycle()) ) / 10;
}

void
Kiosk::roastReadyCommon()
{
  _stateTickAtRoastReady    = _stateTick;

  g_sysMon->printf("--> StRoastReady Achieved, Ready to roast\r");

  // show roast ready on plot
  _roastCurveInitialFalling = false;
}

bool Kiosk::enableMemoryProtectionUnit()
{
  /* Configure the MPU to prevent NULL-pointer dereferencing */
  HAL_MPU_Disable(); // Disable MPU before configuration (also clears MEMFAULTENA)

  MPU_Region_InitTypeDef mpuRegion = {};
  mpuRegion.Enable           = MPU_REGION_ENABLE;
  mpuRegion.Number           = MPU_REGION_NUMBER7;
  mpuRegion.BaseAddress      = 0x0U;                    /* base address (NULL) */
  mpuRegion.Size             = MPU_REGION_SIZE_256B;    /* 2^(7+1) = 256 bytes */
  mpuRegion.AccessPermission = MPU_REGION_NO_ACCESS;    /* no read/write/execute */
  mpuRegion.IsBufferable     = MPU_ACCESS_NOT_BUFFERABLE;
  mpuRegion.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
  mpuRegion.IsShareable      = MPU_ACCESS_NOT_SHAREABLE;
  mpuRegion.TypeExtField     = MPU_TEX_LEVEL0;
  mpuRegion.SubRegionDisable = 0x00U;
  mpuRegion.DisableExec      = MPU_INSTRUCTION_ACCESS_DISABLE;
  HAL_MPU_ConfigRegion(&mpuRegion);

  // Enable MPU with privileged background region; HAL sets MEMFAULTENA, __DSB, __ISB
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

  return true;
}
