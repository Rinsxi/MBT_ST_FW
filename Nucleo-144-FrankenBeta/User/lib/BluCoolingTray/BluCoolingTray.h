// Blu Cooling Tray Controller is more complicated than other stepper
// gate objexcts. it features an optical sensor for position finding and 
// goes through a more complex set of state behaviors for exiting beans
// into the collector bucket
 
#pragma once

#include "StepperGate.h"
#include "StateMachineEvent.h"
#include "systemMonitor.h"
#include "coolingTray.h"

class BluCoolingTray: public StepperGate {
  public:
    BluCoolingTray(DRV8462_StepperDriver * motor_driver, 
                   GPIO_TypeDef  *        positionSensorPort, 
                   uint16_t               positionSensorNumber,  
                   GPIO_TypeDef  *        trayPresentPort, 
                   uint16_t               trayPresentPin,  
                   EventManager  *        TopLevelEventQueue,
                   SystemMonitor *        SysMon,            
                   CoolingTray   *        TrayLatchAndFillStatus ) : StepperGate(motor_driver){

      _stepMode           = DRV8462StepMode::MicroStep4;
      _openSpeedTarget    = 1000.0;
      _closeSpeedTarget   = _openSpeedTarget;
      _accelTarget        = 3000.0;
      _currentLimitTarget = 70.0;

      _optoSensorPinPort   = positionSensorPort;
      _optoSensorPinNumber = positionSensorNumber;
    
      _trayPresentPort     = trayPresentPort;
      _trayPresentPin      = trayPresentPin;

      _externalEventQueue  = TopLevelEventQueue;
      _systemMonitor       = SysMon;

      _trayFillStatus = TrayLatchAndFillStatus;

      _configureSensorPin();
     
      _lastSensorStatus = HAL_GPIO_ReadPin(_optoSensorPinPort, _optoSensorPinNumber);

      if (_motor_driver){
        _motor_driver->setStepsPerRevolution(400 * 10); //10:1 gear ratio, 400 steps per half rev
        _motor_driver->setAccelerationEnabled(false);
      }
      
  
    
  };

  bool getSensorStatus(){
    bool sensorStatus = HAL_GPIO_ReadPin(_optoSensorPinPort, _optoSensorPinNumber) == GPIO_PIN_SET; 
    return sensorStatus;
  };
   
  bool getBluCoolingTrayPresent(){
   this->_trayPresent = HAL_GPIO_ReadPin(_trayPresentPort, _trayPresentPin) == GPIO_PIN_RESET;
   return this->_trayPresent;
  };  

  enum class BluTrayStatus {
    Ready,
    NotReady,
    HomeNotReady,
    SensorError,
    LostHome
  };

  enum class BluTrayState {
    NOT_PRESENT,
    RETURN_TO_SENSOR_HOME,
    FIRST_POS,
    SECOND_POS,
    BACK_TO_START,
    JITTER,
    BACK_TO_START_OVERSHOOT,
    HOME_OFFSET,
    MANUAL_OPEN,
    READY,
    IDLE,
    ERROR,
  };


  bool runStateMachine(){

    if (!_motor_driver) return false;

    autoSelfTest();

    BluTrayState _nextState = _bluTrayState;
    bool sensorStatus = this->getSensorStatus();
    switch ( _bluTrayState ){

      case BluTrayState::NOT_PRESENT:
        if (_stateEntry){
          _motor_driver->disableDriver();
          _bluTrayStatus = BluTrayStatus::Ready;
        }
        break;

      case BluTrayState::RETURN_TO_SENSOR_HOME:
        if (_stateEntry){
          _motor_driver->chip_wake();
          int distanceToHome = this->getHomeOffsetStepTarget();
          if ( distanceToHome == 0 ){
            // skip state if offset is 0
            _nextState = BluTrayState::FIRST_POS;
            break;
          }
          _motor_driver->setCurrentPositionInSteps(0);
          distanceToHome = int(distanceToHome * 1.5);
          // _motor_driver->setTargetPositionInSteps(-distanceToHome);
          _motor_driver->setTargetPositionInRevolutions(-2);//keep direction, but allow tray to do full revolution in search of home
          _motor_driver->setCurrentPercent(this->_currentLimitTarget);
          _motor_driver->enableDriver();
          _motor_driver->processMovement();
        }
        if(sensorStatus){
          _nextState = BluTrayState::FIRST_POS;
        }
        else if ( this->doneMoving() ){
          _nextState = BluTrayState::ERROR;
          _systemMonitor->printf(MsgType::INFO, "BLU Tray State Error in RETURN_TO_SENSOR_HOME\r");
          // _systemMonitor->event( MsgType::AST, EventID::BluCoolingTrayNotMoving , true ,  0 );
        }
        break;
      
      case BluTrayState::FIRST_POS:
        if (_stateEntry){
          _stateTimer = _motor_driver->getMicros();
          _motor_driver->chip_wake();
          _motor_driver->setCurrentPositionInSteps(0);
          _motor_driver->setTargetPositionInRevolutions(0.35);
          _motor_driver->setCurrentPercent(this->_currentLimitTarget);
          _motor_driver->enableDriver();
          _motor_driver->processMovement();
        }
      
        if ( _motor_driver->getMicros() - _stateTimer > 4000 * _milliseconds ){
          _nextState = BluTrayState::SECOND_POS;
        }

        break;

      case BluTrayState::SECOND_POS:
        if (_stateEntry){
          _stateTimer = _motor_driver->getMicros();
          _motor_driver->setTargetPositionInRevolutions(0.8);
          _motor_driver->processMovement();
        }
      
        if ( _motor_driver->getMicros() - _stateTimer > 4000 * _milliseconds ){
          _nextState = BluTrayState::BACK_TO_START;
        }

        break;

      case BluTrayState::BACK_TO_START:
        if (_stateEntry){
          _stateTimer = _motor_driver->getMicros();
          _motor_driver->setTargetPositionInRevolutions(0);
          _motor_driver->processMovement();
        }
      
        if ( this->doneMoving() ){
          _nextState = BluTrayState::JITTER;
        }

        break;

      case BluTrayState::JITTER:
        if (_stateEntry){
          _stateTimer = _motor_driver->getMicros();
          _motor_driver->setCurrentPositionInSteps(0);
          _motor_driver->setTargetPositionInRevolutions(0.1);
          _motor_driver->processMovement();
        }
      
        if ( _motor_driver->getMicros() - _stateTimer > 2000 * _milliseconds ){
          _nextState = BluTrayState::BACK_TO_START_OVERSHOOT;
        }

        break;

      case BluTrayState::BACK_TO_START_OVERSHOOT:
        if (_stateEntry){
           _motor_driver->setTargetPositionInRevolutions(-4);
        }

        if(sensorStatus){
          // TEST_MESSAGE("detected"); 
          _nextState = BluTrayState::HOME_OFFSET;
          // clear alarm condition
          // _systemMonitor->event( MsgType::AST, EventID::BluCoolingTraySensorFault , false ,  0 );
        }

        else if( this->doneMoving() ){
          // Failed to find sensor based home
          // Use this to raise alarm
          this->_stop();
          // _bluTrayStatus = BluTrayStatus::SensorError;
          // _systemMonitor->event( MsgType::AST, EventID::BluCoolingTraySensorFault , true ,  0 );
          _nextState = BluTrayState::ERROR;
          _systemMonitor->printf(MsgType::INFO, "BLU Tray State Error in BACK_TO_START_OVERSHOOT\r");
        }

        break;

      case BluTrayState::HOME_OFFSET:
        if (_stateEntry){
          _motor_driver->setCurrentPositionInSteps(0);
          _motor_driver->setTargetPositionInSteps(this->getHomeOffsetStepTarget());
        }

        if( this->doneMoving() ){
          _nextState = BluTrayState::IDLE;
        }

        // _nextState = BluTrayState::IDLE;

        break;

      case BluTrayState::MANUAL_OPEN:
        if (_stateEntry){
          _bluTrayStatus = BluTrayStatus::NotReady;
          _motor_driver->chip_wake();
          _motor_driver->setTargetPositionInRevolutions(0.5);
          _motor_driver->setCurrentPercent(this->_currentLimitTarget);
          _motor_driver->enableDriver();
          _motor_driver->processMovement();
        }
        if(this->doneMoving()){
          _nextState = BluTrayState::IDLE;
        }
      
        break;

      case BluTrayState::IDLE:
        if (_stateEntry){
          _motor_driver->chip_wake();
          _motor_driver->setCurrentPositionInSteps(0);
          _motor_driver->setTargetPositionInSteps(1);
          _motor_driver->setCurrentPercent(this->_idleHoldingCurrent);
          _motor_driver->processMovement();

          if ( _lastCommand == commands::EXIT ){
            _externalEventQueue->emitEvent(EventManager::Event::BLU_COOLING_TRAY_EXIT);
            _motor_driver->disableDriver();
          }
          else if ( _lastCommand == commands::NONE ){ 
            _motor_driver->disableDriver();
          }
          else {
            _nextState = BluTrayState::READY;
          }

        }
        sensorStatus ? _bluTrayStatus = BluTrayStatus::HomeNotReady : _bluTrayStatus = BluTrayStatus::NotReady;
        

        break;

      case BluTrayState::READY:
        if (_stateEntry){
          _bluTrayStatus = BluTrayStatus::Ready;
          _motor_driver->enableDriver();
        }

        // RFW-854 now that we are using an offset from the sensor position, we can no longer detect this fault condition
        // if ( !sensorStatus ){
        //   _bluTrayStatus = BluTrayStatus::LostHome;
        //   _systemMonitor->event( MsgType::AST, EventID::BluCoolingTraySensorFault , true ,  0 );
        //   // _nextState     = BluTrayState::JITTER;
        //   // _stateExit = true;
        // }

        break;
        
      case BluTrayState::ERROR:
        if (_stateEntry){
          _bluTrayStatus = BluTrayStatus::SensorError;
          _motor_driver->disableDriver();
          _systemMonitor->event( MsgType::AST, EventID::BluCoolingTrayNotMoving , true ,  0 );
        }
        break;
    }

    if ( !this->getBluCoolingTrayPresent() ){
      _nextState = BluTrayState::NOT_PRESENT;
    }
    // handle state entry flags
    if (_nextState != _bluTrayState){
      _stateEntry = true;
    }else {
      _stateEntry = false;
    }

    _bluTrayState = _nextState;
    return true;

  };
  
  bool runMotor() override;
  
  bool exitBeans(){

    // This exit beans block should be for any alarm that purges beans from the drum
    if (g_sysMon->isEventFailDetected( EventID::DrumEmpty,  EventSeverity::AllMask )){
      _systemMonitor->printf(MsgType::INFO, "AutoCollector bean exit command blocked due to Drum_Empty alarm, check tray for unroasted beans and clear alarm to continue \r\n");
      return false;
    }

    if (g_sysMon->isEventFailDetected( EventID::RoastFailedToReachTarget,  EventSeverity::AllMask )){
      _systemMonitor->printf(MsgType::INFO, "AutoCollector bean exit command blocked due to prior roast tracking failure, check tray for underroasted beans and clear alarm to continue \r\n");
      return false;
    }
    // if (_bluTrayStatus != BluTrayStatus::HomeNotReady && _bluTrayStatus != BluTrayStatus::Ready ){
    //   _systemMonitor->printf(MsgType::INFO, "Exit beans called but cooling tray is not in ready position, consider running wake_tray_motor \r");
    //   return false;
    // }

    _systemMonitor->printf(MsgType::INFO, "Executing Autocollector bean exit sequence\r\n");

    
    _bluTrayStatus = BluTrayStatus::NotReady;
    _bluTrayState = BluTrayState::RETURN_TO_SENSOR_HOME;
    _stateEntry = true;
    _lastCommand = commands::EXIT;
    return true;
  }

  bool goToHomePosition(){
    _bluTrayStatus = BluTrayStatus::NotReady;
    if (_motor_driver){
      _motor_driver->enableDriver();
      _motor_driver->setCurrentPercent(this->_currentLimitTarget);
    }
    _bluTrayState = BluTrayState::JITTER;
    _stateEntry = true;
    _lastCommand = commands::WAKE;
    return true;

  }
   
  void openManually(){
    _bluTrayState = BluTrayState::MANUAL_OPEN;
    _stateEntry = true;
    _lastCommand = commands::OPEN_MANUAL;
  }

  void closeManually(){
    _bluTrayStatus = BluTrayStatus::NotReady;
    if (_motor_driver){
      _motor_driver->enableDriver();
    }
    _bluTrayState = BluTrayState::JITTER;
    _stateEntry   = true;
    _lastCommand  = commands::CLOSE_MANUAL;
  }   


  void selfTest(){
    if( _trayFillStatus->getStatus() != CoolingTray::PresentFull ){
      if( _bluTrayState == BluTrayState::IDLE || _bluTrayState == BluTrayState::ERROR ){
        _bluTrayStatus = BluTrayStatus::NotReady;
        if (_motor_driver){
          _motor_driver->enableDriver();
        }
        _bluTrayState = BluTrayState::BACK_TO_START_OVERSHOOT;
        _stateEntry   = true;
        _lastCommand  = commands::TEST;
      }
    }
  }

  void autoSelfTest(){
    // only enable if home offset is 0, otherwise sensor position doesn't define home position
    // starting position is no longer defined by sensor home
    static int motorErrorCount = 0;
    static bool timerStarted = false;
    if( this->getHomeOffsetStepTarget() == 0){
      if(  _bluTrayState != BluTrayState::RETURN_TO_SENSOR_HOME && \
           _bluTrayState != BluTrayState::IDLE && \
           _bluTrayState != BluTrayState::READY && \
           _bluTrayState != BluTrayState::NOT_PRESENT && \
           _bluTrayState != BluTrayState::ERROR){
        if(this->getSensorStatus()){
          if ( !timerStarted ){
            timerStarted = true;
            motorErrorCount = _motor_driver ? _motor_driver->getMicros() : 0;
          }
          //sensor should not read home, this indicates that the motor is not moving
          if( (_motor_driver ? _motor_driver->getMicros() : 0) - motorErrorCount > 2000 * _milliseconds){
            _systemMonitor->printf(MsgType::INFO, "Tray stuck condition detected in Tray State: %d \r", int(_bluTrayState));
            _stateEntry = true;
            _bluTrayState = BluTrayState::ERROR;
            _systemMonitor->event( MsgType::AST, EventID::BluCoolingTrayNotMoving , true ,  0 );
          }
        }
        else{
          timerStarted = false;
          // _systemMonitor->event( MsgType::AST, EventID::BluCoolingTrayNotMoving , false ,  0 );
        }
      }
      else{
        timerStarted = false;
      }
    }
  }

  BluTrayState getTrayState(){
    return _bluTrayState;
  }

  BluTrayStatus getTrayStatus(){
    return _bluTrayStatus;
  }
  protected: 

    enum class commands {
      NONE,
      EXIT,
      WAKE,
      OPEN_MANUAL = NONE,
      CLOSE_MANUAL = NONE,
      TEST = NONE
    };

    commands       _lastCommand          { commands::NONE };
    BluTrayState   _bluTrayState         { BluTrayState::IDLE };
    BluTrayStatus  _bluTrayStatus        { BluTrayStatus::NotReady };

    EventManager  * _externalEventQueue;
    SystemMonitor * _systemMonitor;

    GPIO_TypeDef * _optoSensorPinPort;
    uint16_t       _optoSensorPinNumber;

    GPIO_TypeDef * _trayPresentPort; 
    uint16_t       _trayPresentPin;  

    CoolingTray * _trayFillStatus;

    static const int  _defaultHomeOffset         {0};
    const float       _idleHoldingCurrent        {35.0};

    int getHomeOffsetStepTarget(){
      int32_t homeOffset = _defaultHomeOffset;
      g_nvStore->read( NvStore::Int_BluTrayHomeOffset, homeOffset );
      return homeOffset;
    }

  private:

    bool           _trayPresent              {false};
    bool           _stateEntry               {true};
    bool           _stateExit                {false};
    bool           _lastSensorStatus;
    // uint32_t       _debounceTimer;
    uint32_t       _stateTimer;
    const uint32_t _milliseconds             {1000};
    bool           _bluCoolingSystemPresent  {true};
   
    void           _stop() override;

    void _configureSensorPin(){
      GPIO_InitTypeDef GPIO_InitStruct;
      if(this->_optoSensorPinPort){
        GPIO_InitStruct.Pin = this->_optoSensorPinNumber;
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
        HAL_GPIO_Init(this->_optoSensorPinPort, &GPIO_InitStruct);
      } 
      if(this->_trayPresentPort){
        GPIO_InitStruct.Pin = this->_trayPresentPin;
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(this->_trayPresentPort, &GPIO_InitStruct);
      } 
    }
};
