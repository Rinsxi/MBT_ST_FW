// ---------------------------------------------------------------------------
// BluLoader.h
//    
// Created: 1/10/2024
// Author: Pierre Baudin
// ---------------------------------------------------------------------------
//
// An object for interfacing with the Blu System for consecutive roasting
//
// ~Commands~        |  ~Request~      |  ~Purpose~
// ------------------|----------------|-----------------
// Weight	           | BCP 0 GALW\r	  | return the number of kg of beans present in the loader
// Load 	           | BCP 0 SALL\r	  | loads a single batch (1.5 kg) of beans into the hopper
// Ver  	           | MISC 0 GALV\r	| returns the BLU firmware version
// Tare 	           | BCP 0 GALT\r	  | 
// Purge	           | BCP 0 SALP\r	  | 
// Stop 	           | BCP 0 SASS\r	  | 
// Exit 	           | BCP 0 SALX\r\n	| Exit beans from tray
// BLU Hardware Conf | BCP 0 GALS\r\n	| BLU hardware present
// EXT Hardware Conf | BCP 0 GALX\r\n	| Extended Chaff Hardware
// Change 	         | BCP 0 SALCX\r	| Purges existing beans and prepares for new ones

#pragma once


#include "serialPortAsync.h"
// #include "FifoParser.h"
#include "systemMonitor.h"
#include "token.h"
#include "StateMachineEvent.h"
#include "StepperGate.h"
#include "BluCoolingTray.h"

class BluLoader : public SerialPortObserver {
public:
  BluLoader(SerialPortAsync * SerialPort, EventManager * TopLevelEventQueue, uint32_t (*MillisTimer)(), BluCoolingTray * BluTrayStepperGate = nullptr): 
    _SerialPort(SerialPort), 
    _externalEventQueue(TopLevelEventQueue),
    _bluTrayExitGate(BluTrayStepperGate) {

      SerialPort->registerObserver(this);
      _queue = new Token();

      _millis = MillisTimer;
  };

  // static void SetSystemTimer(uint32_t (*millis)()){
  //   _millis = millis;
  // }; 
  // getMillis here for unit testing
  uint32_t getMillis() {
    return this->_millis();
  };

  enum Commands {
    RESET,
    GET_WEIGHT,
    LOAD_BEANS_INTO_HOPPER,
    GET_VERSION,
    TARE_SCALE,
    PURGE_CHUTE,
    STOP,
    EXIT_BEANS_FROM_TRAY,
    GET_HARDWARE_CONFIG,
    GET_CHAFF_CONFIG,
    CALIBRATE_3KG,
    CHANGE_BEANS,
    IGNORED,
  };

  static constexpr char const * const bluCommandStr[] = {
    "Reset\r\n",
    "W", //weight
    "L", //load
    "Ver\r\n",
    "Tare\r", //Tare
    "Purge\r\n",
    "Stop\r\n",
    "X", //Exit
    "BLU Hardware Conf\r\n",
    "EXT Hardware Conf\r\n",
    "Cal\r",
    "Change\r\n",
    "",
  };

  void sendStringDirect(char * command){
    _SerialPort->writeStr(command);
  }

  void sendCommand(Commands command){

    if( _bluTrayExitGate && command == Commands::EXIT_BEANS_FROM_TRAY){
      //if we directly control the cooling tray
      if (_bluTrayExitGate->exitBeans()){
        // returns true if successfully starts
        // _externalEventQueue->emitEvent(EventManager::Event::BLU_COOLING_TRAY_EXIT);
        _waitingForExitAck = false;
      }
      else {
        // if tray exit not successfully started then use retry logic
        // from original blu comms. unlikely that this will ever be
        // needed
        // _waitingForExitAck = true;
        // _lastExitTransmitTime = this->_millis();
      }
    }
  
    else {
      // else do standard serial comms based method
      _SerialPort->writeStr(bluCommandStr[command]);

      unansweredComm ++;
       
      // Document transmissions that await async response
      switch (command){
        case Commands::LOAD_BEANS_INTO_HOPPER:
          _waitingForLoadAck = true;
          _lastLoadTransmitTime = this->_millis();
          _weightBeforeLoad = getWeight();
          break;
        case Commands::EXIT_BEANS_FROM_TRAY:
          _waitingForExitAck = true;
          _lastExitTransmitTime = this->_millis();
          break;
        default:
          break; 
      }
    }
  };

  float getWeight() { 
    if(successCount == 0 || unansweredComm > 30){
      return -1;
    }
    return _weight; 
  };   

  void pollTask(){
    // Check if any response acks are timed out while Blu is present
    if (_bulkLoaderPresent){
      if ( _waitingForLoadAck && _millis() - _lastLoadTransmitTime >= _retryTimeout ){
          this->sendCommand(Commands::LOAD_BEANS_INTO_HOPPER);
          // _externalEventQueue->emitEvent(EventManager::Event::BLU_LOAD_FAILED);
          _lastLoadTransmitTime = _millis();
      }
      if ( _waitingForLoadComplete && _millis() - _lastLoadAckTime >= _loadTimeout ){
          _externalEventQueue->emitEvent(EventManager::Event::BLU_LOAD_FAILED);
          _waitingForLoadComplete = false;
      }
      else if (strstr(versionStr, "unknown") != NULL) {
        if (_millis() - _lastVersionRequestTime >= _versionRequestInterval){ 
          this->sendCommand(Commands::GET_VERSION);
          _lastVersionRequestTime = _millis();
        }
      }
        // _waitingForLoadAck = false;
        // this->sendCommand(Commands::LOAD_BEANS_INTO_HOPPER);
        // _lastLoadTransmitTime = _millis();
      else if (_waitingForExitAck && _millis() - _lastExitTransmitTime >= _retryTimeout ){
        this->sendCommand(Commands::EXIT_BEANS_FROM_TRAY);
        _lastExitTransmitTime = _millis();
      }
      // otherwise just update the weight value
      else if (_millis() - _lastWeightRequestTime >= _weightRequestInterval){ 
        _lastWeightRequestTime = _millis();
        this->sendCommand(Commands::GET_WEIGHT);
      }
    }
    // else request weight anyway to detect connection of blu
    // and set waiting to false
    else if (_millis() - _lastWeightRequestTime >= _weightRequestInterval){ 
      this->sendCommand(Commands::GET_WEIGHT);
      _lastWeightRequestTime = _millis();
      _waitingForLoadAck = false;
      _waitingForExitAck = false;
    }


    if( successCount == 0 || unansweredComm > 30 ){
      // autoCollector is separate from bulkLoader and controlled directly through
      // ST on main board. That means that no Blu unit comm only tells us  
      // bulk loader is not present
      _bulkLoaderPresent = false;
    }

  }
  

  bool bulkLoaderPresent()      { return _bulkLoaderPresent; }

  bool autoCollectorPresent(){ 
    if( _bluTrayExitGate ){
      return _bluTrayExitGate->getBluCoolingTrayPresent();
    }
    return false;
  }

  void charArrived_ISR(char c){
    _queue->addChar(c);
    if( c == ':' ){
      successCount++;
      // if (parseLoadResponseFromToken()){
      //   _externalEventQueue->emitEvent(EventManager::Event::BLU_HOPPER_LOADED);
      //   _waitingForLoadAck = false;
      // }
      // if (parseExitResponseFromToken()){
      //   _externalEventQueue->emitEvent(EventManager::Event::BLU_COOLING_TRAY_EXIT);
      //   _waitingForExitAck = false;
      // }
      if (parseWeightFromToken()){
      } 
      else if (parseResponseFromToken("l0:")){
        g_sysMon->printf(MsgType::INFO, "BLU load command acknowledgement received \r"); 
        _lastLoadAckTime = _millis();
        _waitingForLoadAck = false;
        _waitingForLoadComplete = true;
      }
      else if (parseResponseFromToken("l1:")){
        _externalEventQueue->emitEvent(EventManager::Event::BLU_HOPPER_LOADED);
        _waitingForLoadAck = false;
        _waitingForLoadComplete = false;
        g_sysMon->printf(MsgType::INFO, "BLU load complete received \r"); 
      }
      else if (parseResponseFromToken("t0:")){
        g_sysMon->printf(MsgType::INFO, "BLU scale tared response received \r"); 
      }
      else if (parseResponseFromToken("c0:")){
        g_sysMon->printf(MsgType::INFO, "BLU scale calibration response received \r"); 
      }
      else if (parseResponseFromToken("s0:")){
        g_sysMon->printf(MsgType::INFO, "BLU motor stop response received \r"); 
        if(_waitingForLoadComplete){
          _waitingForLoadComplete = false;
          _externalEventQueue->emitEvent(EventManager::Event::BLU_LOAD_INTERRUPTED);
        }
      }
      else if (parseResponseFromToken("p0:")){
        g_sysMon->printf(MsgType::INFO, "BLU purge response received \r"); 
        if(_waitingForLoadComplete){
          _waitingForLoadComplete = false;
          _externalEventQueue->emitEvent(EventManager::Event::BLU_LOAD_INTERRUPTED);
        }
      }
      else if (parseResponseFromToken("ch0:")){
        g_sysMon->printf(MsgType::INFO, "BLU change command acknowledgement received \r"); 
        _lastLoadAckTime = _millis();
        _waitingForChangeAck = false;
        _waitingForChangeComplete = true;
      }
      else if (parseResponseFromToken("ch1:")){
        g_sysMon->printf(MsgType::INFO, "BLU change complete \r"); 
        _waitingForChangeComplete = false;
      }
      else if (parseResponseFromToken("ch2:")){
        g_sysMon->printf(MsgType::INFO, "BLU change First load complete \r"); 
      }
      else if (parseResponseFromToken("error:")){
        g_sysMon->printf(MsgType::INFO, "BLU error response received \r"); 
        // Clear all waiting flags since an error occurred
        if(_waitingForLoadAck || _waitingForLoadComplete){
          _waitingForLoadAck = false;
          _waitingForLoadComplete = false;
          _externalEventQueue->emitEvent(EventManager::Event::BLU_LOAD_FAILED);
        }
        if(_waitingForChangeAck || _waitingForChangeComplete){
          _waitingForChangeAck = false;
          _waitingForChangeComplete = false;
          // Emit load failed event for change errors as well
          _externalEventQueue->emitEvent(EventManager::Event::BLU_LOAD_FAILED);
        }
      }
      else if (parseVersionFromToken()){
      } 

     _queue->clear();
      if (successCount > 0){
        // if BLU is answering, then it's present 
        _bulkLoaderPresent = true;
      }

    unansweredComm = 0;
    } 
  };

  const char* string() const { return _queue->string(); }
  int strlen() { return _queue->strlen(); }
  void clear() { _queue->clear(); }
  int getFailCount() { return unansweredComm; }
  int getSuccessCount() { return successCount; }
  char * version() { return versionStr; };

  // blocking comms function is not worth using, functionality maintained for testing
  const char * sendCommandAndGetResponseBlocking(Commands command, uint32_t timeoutDurationMillis);

private:

  static uint32_t (*_millis)();

  SerialPortAsync *  _SerialPort;
  Token * _queue;

  BluCoolingTray * _bluTrayExitGate {nullptr};
  // Command  _commandAwaitingResponse;
  bool     _waitingForLoadAck = false;
  bool     _waitingForLoadComplete = false;
  bool     _waitingForChangeAck = false;
  bool     _waitingForChangeComplete = false;
  bool     _waitingForExitAck = false;
  uint32_t _lastLoadTransmitTime;
  uint32_t _lastLoadAckTime;
  uint32_t _lastExitTransmitTime;
  uint32_t _lastWeightRequestTime {0};
  uint32_t _lastVersionRequestTime {0};
  
  static const uint32_t seconds = 1000;
  
  char versionStr[40] {"unknown"};
  
  const uint32_t _retryTimeout = 15 * seconds;
  const uint32_t _loadTimeout = 120 * seconds;
  const uint32_t _weightRequestInterval = 2 * seconds;
  const uint32_t _versionRequestInterval = 7 * seconds;

  volatile bool _bulkLoaderPresent = false;
  volatile bool _autoCollectorPresent   = false;
  // small buffer for parsing weight value string
  char weightStr[8] {""};

  float _weightBeforeLoad;
  const int _weightDeltaThreshold = 2;
  volatile float _weight;
  volatile int successCount = 0;
  volatile int unansweredComm = 0;

  EventManager * _externalEventQueue;
  
  bool parseWeightFromToken();
  bool parseLoadResponseFromToken();
  bool parseExitResponseFromToken();
  bool parseResponseFromToken(const char* successStr);
  bool parseVersionFromToken();
};
