// ---------------------------------------------------------------------------
// kiosk.h
//
// Description: Contains the top-level Kiosk class.
//
// Created: 8/24/2015
// ---------------------------------------------------------------------------

#pragma once

#include "switch.h"
#include "digitalOutput.h"
#include "hwPwm.h"
#include "opto.h"
#include "tempSensor.h"
#include "v1TempSensor.h"
#include "v2TempSensor.h"
#include "mcp960x.h"
#include "boardRev.h"
#include "sr1BoardRev.h"
#include "cmdParser.h"
#include "responseWriter.h"
#include "cmd.h"
#include "response.h"
#include "delayTimer.h"
#include "serialPortAsync.h"
#include "roaster.h"
#include "swPwm.h"
#include "controller.h"
#include "limiter.h"
#include "adComms.h"
#include "fifoParser.h"
#include "config.h"
#include "version.h"
#include "autoControl.h"
#include "motor.h"
#include "beanLoad.h"
#include "beanDrop.h"
#include "solenoid.h"
#include "stats.h"
#include "log.h"
#include "units.h"
#include "mainBlower.h"
#include "flashReg.h"
#include "options.h"
#include "systemMonitor.h"
#include "response.h"
#include "interlock.h"
#include "highVoltage.h"
#include "quadDecoder.h"
#include "bypassEvt.h"
#include "ticStepper.h"
#include "inflection.h"
#include "selfTest.h"
#include "pcf8575.h"
#include "token.h"
#include "inletAdjust.h"
#include "coolingTray.h"
#include "analogChannel.h"
#include "acVoltage.h"
#include "heater.hpp"
#include "BluLoader.h"
#include "SmartTimer.h"
#include "StateMachineEvent.h"
#include "I2cMultiplexer.h"
#include "Motor-MCT8329a.h"
#include "FlexyStepper.h"
// #include "TI-SPI-Chip.h"
#include "Motor-DRV8711.h"
#include "Motor-DRV8462.h"
#include "StepperGate.h"
#include "drumBypassStepper.h"
#include "drumAgitatorStepper.h"
#include "BluCoolingTray.h"

#include "LogItem.h"

#include "main.h"
// #include "SubStateMachines.h"
// #include <stdio.h>

//forward declaration to break circular dependency
class      ST_RESET_StateMachine; 
class    ST_STANDBY_StateMachine;
class ST_INITIALIZE_StateMachine;
class      ST_READY_StateMachine;
class    ST_PREHEAT_StateMachine;
class      ST_ROAST_StateMachine;
class       ST_COOL_StateMachine;
class      ST_PURGE_StateMachine;
// class   ST_SHUTDOWN_StateMachine;
// class    ST_OFFLINE_StateMachine;
// class      ST_ERROR_StateMachine;

class Kiosk {
public:
  Kiosk(Config *);
  Kiosk();
  ~Kiosk() {};
  
#include "eStates.inc"
  //  enum E_States {
  //    ST_RESET                 = 0,
  //    ST_INITIALIZE            = 1,
  //    ST_OFFLINE               = 2,
  //    ST_READY                 = 3,
  //    ST_PREHEAT               = 4,
  //    ST_ROAST                 = 5,
  //    ST_COOL                  = 6,
  //    ST_SHUTDOWN              = 7,
  //    ST_ERROR                 = 8,
  //    ST_STANDBY               = 9,
  //    ST_PURGE                 = 10,
  //    ST_PREHEAT_WHILE_COOLING = 11,
  //    ST_MAX_STATES,
  //  };

  E_States state() const { return _currentState; }
  E_States getState() const { return _currentState; }
  bool     activeState() { return  ST_PREHEAT == _currentState 
                              || ST_ROAST  == _currentState 
                              || ST_COOL   == _currentState; }
  bool    mainBlowerOnState()
  {
    return
      ST_READY == _currentState
      || ST_PREHEAT == _currentState 
      || ST_ROAST  == _currentState 
      || ST_COOL   == _currentState;
  }

  EventManager MainEventManager = EventManager(&_eventRingBuffer);
  //substate machines
  ST_RESET_StateMachine       * _ST_Reset;
  ST_STANDBY_StateMachine     * _ST_Standby;
  ST_INITIALIZE_StateMachine  * _ST_Initialize;
  ST_READY_StateMachine       * _ST_Ready;
  ST_PREHEAT_StateMachine     * _ST_Preheat;
  ST_ROAST_StateMachine       * _ST_Roast;
  ST_COOL_StateMachine        * _ST_Cool;
  ST_PURGE_StateMachine       * _ST_Purge;
  // ST_SHUTDOWN_StateMachine    * _ST_Shutdown;
  // ST_OFFLINE_StateMachine     * _ST_Offline;
  // ST_ERROR_StateMachine       * _ST_Error;
  LoggerList                  * _logItemList;

  
  int initializeMotorPower();
  void run();            // contains program main loop, does not return
  void powerIsOff_ISR(); // gets called by an ISR if main power drops out
  void controlSystemCoolingFan();
  
  enum PreheatStatus {
    None,
    Cooling,
    Heating,
    Ready,
    Profile,
    Hopper,
    Drop,
    Exit,
    BeansInHopper,
    TrayProblem,
    PreheatStatusNum,
  };
  static char const * const strPreheatStatus[static_cast<size_t>(PreheatStatusNum)];

  enum RoastReadyConditions {
    BlowerTempReady       = 1 << 0,
    BypassInletTempReady  = 1 << 1,
    DrumTempReady         = 1 << 2,
    InletTempReady        = 1 << 3,
    InletTempPeak         = 1 << 4,
  };

  static int const StageOneReadyConditions
  { DrumTempReady
    | BypassInletTempReady
    | BlowerTempReady
  };

  static int const StageTwoReadyConditions
  { InletTempReady };

  enum PreheatStates {
    StNull,
    StStageOneReady,
    StStageTwoReady,
    StStageThreeReady,
    StRoastReady,
  };



  DRV8711_StepperDriver   * _drumAgitatorDriver    {nullptr}; 

  DRV8462_StepperDriver   * _beanLoadMotorDriver {nullptr}; 
  BeanLoadStepperGate     * _beanLoadStepperGate {nullptr}; 

  DRV8462_StepperDriver   * _beanSlideMotorDriver {nullptr}; 
  BeanSlideStepperGate    * _beanSlideStepperGate {nullptr}; 

  DRV8462_StepperDriver   * _heaterBypassMotorDriver {nullptr}; 
  HeaterBypassStepperGate * _heaterBypassStepperGate {nullptr}; 

  DRV8462_StepperDriver   * _bluCoolingTrayMotorDriver {nullptr}; 
  BluCoolingTray          * _bluCoolingTrayStepperGate {nullptr}; 

  BodineMotor             *_mainBlowerBldcDriver     {nullptr};
  CoolerMotor             *_coolerBldc      {nullptr};
  CoolerMotor             *_coolerBldcTwo   {nullptr};
  I2cMultiplexer          *_i2cMultiplexer  {nullptr};

  MCT8329a_BldcDriver     *_bldcMotorList[3] {nullptr};

  MCT8329a_StateMachine * _coolerBlowerOneStarter {nullptr};
  MCT8329a_StateMachine * _coolerBlowerTwoStarter {nullptr};
  MCT8329a_StateMachine * _mainBlowerStarter      {nullptr};
  
  AcVoltage               *_acVoltage       {nullptr};

  DigitalOutput          *_beanLoadDirPin       {nullptr}; 
  DigitalOutput          *_bypassDirPin         {nullptr};   // The SWITCH commands originally pointed to digital outputs, but as we progressed
  DigitalOutput          *_bluCoolingTrayDirPin {nullptr};   // we made these be ways to access all of the various objects with defined functions
  DigitalOutput          *_beanSlideDirPin      {nullptr};   // for each so we provided api for all of the open, close, on, off, etc.
  DigitalOutput          *_drumAgitatorDirPin   {nullptr};   // for each so we provided api for all of the open, close, on, off, etc.
  // The point of the comment is that though we don't have switch objects for
  // the SW_UNITS, we still use these in our API. DON'T REMOVE!!!
  enum SW_UNITS {
    COOLER_AGITATOR_UNIT        = 0,
    BEAN_LOAD_UNIT              = 3,  // Invalid switch
    BEAN_EXIT_UNIT_UNUSED       = 4,  // deprecated: bean exit removed
    DRUM_AGITATOR_REV_UNIT      = 5,
    WATER_PUMP_UNIT             = 6,
    BEAN_DROP_OPEN_UNIT         = 7,
    BEAN_DROP_CLOSE_UNIT        = 8,
    MAIN_BLOWER_REV_UNIT        = 9,   // only used for test
    PNEUMATIC_CHECK_VALVE       = 10,
    V24_MOTOR_UNIT              = 11,
    DRUM_AGITATOR_RESET         = 12,
    MAIN_BLOWER_RESET           = 13,
    EXHAUST_BLOWER_RESET        = 14,
    BLU_COOLING_TRAY_RESET      = 15,
    EXHAUST_BLOWER_TWO_RESET    = 16,
    COOLER_FAN1_UNIT            = 17,
    COOLER_FAN2_UNIT            = 18,
    COOLER_FAN3_UNIT            = 19,
    COOLER_FAN4_UNIT            = 20,
    BLDC_ADDRESSES_RESET        = 21,
    SW_UNITS_NUM,
  };
 enum class BeanSlideStepperGateUnit
 {
    SetCurrentLimit,
    SetOpenTravelDistance,
    SetCloseTravelDistance,
    GetOpenTravelDistance,
    GetCloseTravelDistance,
    SetSpeed,
    SetAccel,
    NumUnits
 };

private:
  RingBuffer _eventRingBuffer = RingBuffer();

  int   _kDeviceShutdownDelay_ms;

  bool  _fwDebug;
  int   _heatingTick;
  static char const * const strStates[];

  PreheatStates  _roastReady {StStageOneReady};

  bool  roastReady();

  enum TestMode {
    // define bit positions for multiple selections
    SaveTestMode2NVStore        = 0x1<<0, // 0x0001
    SetFwDebug                  = 0x1<<1, // 0x0002
    FlashRegTimer               = 0x1<<2, // 0x0004
    EraseNvRegFlash             = 0x1<<3, // 0x0008
    MainBlowerTest              = 0x1<<4, // 0x0010(16)
    LogRoastCurveDownload       = 0x1<<5, // 0x0020(32)
    RoasterHotTest              = 0x1<<6, // 0x0040(64)
    ShortCoolCycle              = 0x1<<7, // 0x0080(128)
    LogMotorStatusRegisters     = 0x1<<8, // 0x0100(256)
    UnlimitedPreheatTime        = 0x1<<9, // 0x0200(512)
    DefeatPowerInterlock        = 0x1<<10,// 0x0400(1024)
    LogCmdProcessing            = 0x1<<11,// 0x0800(2048)
    BatchRoastingTest           = 0x1<<12,// 0x1000(4096)
    BypassDebugMode             = 0x1<<13,// 0x2000(8192)
    CoolBeansInDrumTest         = 0x1<<14,// 0x4000)16384)
    BypassDisable               = 0x1<<15,// 0x8000(32,678)
    ForceRoastReady             = 0x1<<16,// 0x10000 (65,536)
    LogInletSettings            = 0x1<<17,// 0x20000 (131,072)
    MimicFrozenMainBlowerChip   = 0x1<<18,// 0x40000 (262,144)
  };

  // convenience function(s):
  bool doMainBlowerTest(){ return 0 != (_testMode & MainBlowerTest);};
  bool unlimitedPreheatTime(){
    return
        0 != (_testMode & MainBlowerTest)
    ||  0 != (_testMode & UnlimitedPreheatTime)
    ; };

  char const * preheatStatusStr(PreheatStatus const);
  PreheatStatus preheatStatus();


  // Digital Outputs  Note: 26Apr2020 remove the non advanced I/O board cases, causes ambiguity
  // Clean up Jan2024 for Shop Roaster

  enum LogLevel {
    NORMAL                = 0,
    SUPPRESS_ROAST_CURVE,
    NUM_LOG_LEVELS,
  };
  LogLevel _logLevel;

  Config *_config {nullptr};


  // Digital Inputs

  const Opto::Name  SELF_TEST_BELLY_DROP_SOL        = Opto::OPTO_102;
  const Opto::Name  SELF_TEST_SPARE_SOL_1           = Opto::OPTO_103;
  const Opto::Name  SELF_TEST_BEAN_LOAD_SOL         = Opto::OPTO_104;
  const Opto::Name  SELF_TEST_SPARE_SOL_2           = Opto::OPTO_105;
  const Opto::Name  SELF_TEST_PNE_SOL               = Opto::OPTO_106;
  const Opto::Name  SELF_TEST_SPARE_SOL_3           = Opto::OPTO_107;
  const Opto::Name  SELF_TEST_SPARE_SOL_4           = Opto::OPTO_108;
  const Opto::Name  SELF_TEST_SPARE_SOL_5           = Opto::OPTO_109;
  const Opto::Name  SELF_TEST_COOLER_BLWR           = Opto::OPTO_110;
  const Opto::Name  SELF_TEST_SPARE_PWM             = Opto::OPTO_111;
  const Opto::Name  SELF_TEST_DOUT35                = Opto::OPTO_112;
  const Opto::Name  SELF_TEST_BL_EMAG               = Opto::OPTO_113;
  const Opto::Name  SELF_TEST_CONT_HOLD             = Opto::OPTO_114;
  const Opto::Name  SELF_TEST_CONT_MOMTRY           = Opto::OPTO_115;

  const Opto::Name  V24_MOTOR_MONITOR               = Opto::OPTO_24;    // unit 22
  const Opto::Name  V12_MONITOR                     = Opto::OPTO_21;    // unit 45
  // components
  HwPwm            *_hwPwm[HwPwm::NUM_PWM_OUTPUTS]      {nullptr};
  Opto             *_opto[Opto::NUM_OPTOS]              {nullptr};
  Opto             *_optoMainHeaterTemp                 {nullptr};
  Opto             *_optoMainBlower                     {nullptr};
  Opto             *_inputILFuture                      {nullptr};
  Opto             *_trayIsPresent                      {nullptr};
  Opto             *_bucketIsPresent                    {nullptr};
  Opto             *_chaffCanIsPresent                  {nullptr};
  TempSensor       *_tempSensor[TempSensor::NumMaxTcs]  {nullptr};
  TcBoard          *_tcBoardI2C1                        {nullptr};
  TcBoard          *_tcBoardI2C3                        {nullptr};
  DelayTimer       *_delayTimer                         {nullptr};

  SerialPortAsync  *_debugSerialPort                    {nullptr};

  SerialPortAsync  *_hostSerialPort                     {nullptr};
  CmdParser        *_hostCmdParser                      {nullptr};
  ResponseWriter   *_hostRespWriter                     {nullptr};

  CmdParser        *_amCmdParser                        {nullptr};
  ResponseWriter   *_amRespWriter                       {nullptr};

  SerialPortAsync  *_bluSerialPort                      {nullptr};
  DigitalOutput    *_bluDrvEnable                       {nullptr};
  DigitalOutput    *_bluRcvDisable                      {nullptr};
  BluLoader        *_bluLoader                          {nullptr};

  DigitalOutput    *_mainBlowerDrvOff                      {nullptr};
  DigitalOutput    *_exhaustDrvOff                         {nullptr};  
  // FifoParser       *_mbCmdParser                        {nullptr};
  // ResponseWriter   *_mbRespWriter                       {nullptr};

  DigitalOutput    *_debugLed                           {nullptr};

  Roaster          *_roaster                            {nullptr};
  SwPwm            *_airHeaterPwm                       {nullptr};
  DigitalOutput    *_airHeaterOutput                    {nullptr};

  DigitalOutput     *_beanLoadOpenMain                  {nullptr};
  DigitalOutput     *_beanDropOpenValve                 {nullptr};
  DigitalOutput     *_contactorHoldFFd                  {nullptr};
  DigitalOutput     *_contactorMomentaryFFck            {nullptr};
  Opto              *_contactorCoil                     {nullptr};
  DigitalOutput     *_testSync                          {nullptr};
  DigitalOutput     *_bypassMotorPhaseOutput            {nullptr};
  DigitalOutput     *_bypassStepperReset                {nullptr};
  DigitalOutput     *_bypassStepperPower                {nullptr};
  DigitalOutput     *_bypassDigitalOutput               {nullptr};
  DigitalOutput     *_electronicsCoolingFan             {nullptr};
  DigitalOutput     *_systemCoolingFan1                 {nullptr};
  DigitalOutput     *_systemCoolingFan2                 {nullptr};
  DigitalOutput     *_systemCoolingFan3                 {nullptr};
  DigitalOutput     *_systemCoolingFan4                 {nullptr};
  DigitalOutput     *_coolingBoosterFan                 {nullptr};

  I2CBus            *_i2c1                              {nullptr};
  I2CBus            *_i2c2                              {nullptr};
  I2CBus            *_i2c3                              {nullptr};
  BoardRev          *_aioBoard                          {nullptr};
  PCF8575           *_ioExpander                        {nullptr};
  BoardRev          *_controlBoard                      {nullptr};
  Sr1BoardRev       *_sr1Board                          {nullptr};
  PID               *_airController                     {nullptr};
  PID               *_inletPID                          {nullptr};
  PID               *_roastLimiter                      {nullptr};
  PID               *_blowerLimiter                     {nullptr};

  DigitalOutput     *_boardEnable1p3                    {nullptr};

  DeltaAverage      *_airDeltaAverage                   {nullptr};
  DeltaAverage      *_catDeltaAverage                   {nullptr};
  DeltaAverage      *_auxDeltaAverage                   {nullptr};
  DeltaAverage      *_blowerDeltaAverage                {nullptr};
  DeltaAverage      *_roastDeltaAverage                 {nullptr};

  PID               *_pids[PID::NUM_PIDS]               {nullptr};
  AutoControl       *_autoControl     {nullptr};


  

  //motors
  Motor             *_mainBlower      {nullptr};
  Motor             *_drumAgitator    {nullptr};
  Motor             *_coolerBlower    {nullptr};
  Motor             *_coolerBlowerTwo {nullptr};
  SelfTest          *_selfTest        {nullptr};

  BeanLoad          *_beanLoad        {nullptr};
  BeanDrop          *_beanDrop        {nullptr};
  CoolingTray       *_tray            {nullptr};


  Stats             *_statsDrop         {nullptr};
  Stats             *_statsRoast        {nullptr};
  Stats             *_statsBlowerEffort {nullptr};

  FlashReg          *_nvStore         {nullptr};
  Options           *_options         {nullptr};

  Interlock         *_interlock       {nullptr};
  Opto              *_interlockList[Interlock::NumInterlocksMax] 
                                      {nullptr};

  HighVoltage       *_highVoltage     {nullptr};
  Heater            *_heater           {nullptr};

  TempSensor        *_roastTempSensor {nullptr};

  Bypass            *_bypass          {nullptr};
  Opto              *_bypassIsOpen    {nullptr};
  Opto              *_bypassIsClosed  {nullptr};

  TicStepper        *_bypassStepper   {nullptr};

  Inflection        *_inletInflection     {nullptr};
  Inflection        *_drumTempInflection  {nullptr};

  AnalogChannel     *_iSense              {nullptr};
  AnalogChannel     *_coolingFanCurrent   {nullptr};

  AnalogChannel     *_analogChannels[int(AnalogChannels::Num)]
  { nullptr };
  // state
  // Any that are set from the API really need to be volatile!
  volatile bool             _enabled;
  volatile int              _testValue;
  volatile bool             _resetProcessor;
  volatile bool             _shutDownSystem;
  volatile int              _systemShutdownDelay_sec;

  //
  // kioskTask state variables
  //
  volatile unsigned int     _logLineCount;
  volatile unsigned int     _testMode;
  volatile bool             _roastRequestPending  {false};
  volatile bool             _forceRoastEntry      {false};
  volatile bool             _preserveBeanSlide    {false};
  volatile bool             _genericPreheat       {false};
  volatile bool             _coolRequestPending   {false};

  float                     _preheatTarget;
  float                     _previousPreheatTarget;
  bool                      _roastSetPointIsPreheat;
  volatile bool             _roastCurveInitialFalling;
  float                     _finalRoastTemp       {0.0};
  float                     _finalRoastError      {0.0};
  int                       _finalRoastTime;
  int                       _actualRoastDuration  {0};
  float                     _computedCatMaxTempC;
  float                     _preheatOffset        {0.0};
  float                     _drumPositiveMargin   {0.0};
  float                     _drumNegativeMargin   {0.0};
  bool                      _roastDirectToPreheat {false};
  bool                      _roastSuspended       {false};
  float                     _auxTargetTrackDeltaC {0.0};

  int                       _maxRoastVFDfreq;
  int                       _maxManualVFDfreq;

  volatile unsigned int     _srpCount;
  volatile unsigned int     _roastReadyCount;
  int                       _roastReadyConditions;
  bool                      _forceRoastReady       {false};
  size_t                    _stageTwoTick {0};
  float                     _peakRoastCriteria;

  bool                      _roastIntCleared;

  // int                       _eventTick {0};
  int                       _dropTick;
  int                       _stateTick; // Ticks in a given state
  int                       _stateTickAtRoastReady  {0};
  int                       _coolTickUpS;  // Bean cooler tick up counter
  int                       _timerUntilExitingDownS; // Bean cooler down counter
  int                       _preheatTimeoutDownS {0}; // Preheat Timeout down counter
  bool                      _updateCoolTimers{true};
  bool                      _beansCooled{false};

  Kiosk::E_States           _currentState, _previousState, _nextState;
  bool                      _standbyRequestPending          {false};
  bool                      _osReset;       // one-shot
  bool                      _osInitialize;  // one-shot
  bool                      _beanLoadComplete;
  bool                      _post1Passed = false;       // one-shot
  float                     _maxDeltaT[5];

  bool                      _terminateRoastOnTemperature;

  const int                 _preheatCoefficientDefaults[2]  = {1, 0};
  int                       _preheatCoefficients[2]         = {_preheatCoefficientDefaults[0], _preheatCoefficientDefaults[1]};

  int                       _ct2OffCount;       // Contactor (CT2) off count for debounce
  bool                      _roastDrumBusy;     // Beans in drop for roasting or in the process of being dropped into cooler
  bool                      _beansStillInDrum;  // Beans are in the drum, even if we don't want them there!
  bool                      _beansStayInCooler; // Beans are in the cooler, and we want to keep them there indefinitely
  bool                      _coolerBlowerFailCool;  // Cooler blower reports fail at the beginning of cool
  bool                      _enableBackToBackRoasts;
  bool                      _preCooling;
  bool                      _preCoolNeeded;
  float                     _beanFrChargeTempC {0.0}; // Bean Fr TC temperature at charge (start of roast)
  float                     _beanFrFallingDiffC {0.0}; // Difference in beanFr temperature between start of roast and turnaround
  bool                      _beansInDrumConfirmed{false};
  bool                      _fanShouldBeOn = false;
  bool                      _preheatToRoastTransition = false; // Flag to track transition from preheat to roast
  #ifdef DEBUG
  bool                      _enableMemoryProtectionUnit {true};
  #else
  bool                      _enableMemoryProtectionUnit {false};
  #endif
  

  unsigned int              _testAuxHeaterOnSeconds;
  unsigned int              _commandToProcessCount;

  volatile char             _roastID[Token::kMaxNumChars] = {};

  /* roast state variables */
  float _lastRoastSetPoint = 10000.0;
  bool  _roastCurveRising = false;


  // private functions
  bool enableMemoryProtectionUnit();
  int heaterPower();
  void _displayMaxDeltaT();
  void executeCommand(Cmd, Response&);
  void resetProcessor();
  void shutDownSystem();
  void setAutoControl(AutoControl *autoControl, Kiosk::E_States state);
  // - kioskComm.cpp
  bool checkComms();
  void commRxTask();
  // - kioskTask.cpp
  void hbTask();
  void uiTask();

  void runHSM(uint32_t curTime);
  void statePollTask();
  void stateLogTask();
  void readTcStatusRegisters();
  // - kioskState.cpp
  void state(const E_States req);
  void logVersion();
  void logHeapWatermark();
  void _initializeMechanisms();
  void _temperatureControlOff();
  void healthCheck();
  void expelBeans();
  void shutdownDrum();
  void softShutdownDrum();
  void beanCoolerShutdown();
  void coolInDrumDuringCool();
  void doMonitorActionEvents();
  void coolStart();
  void coolBeans();
  void advanceCoolCounters();
  void requestCoolBeansInDrum();
  void passiveCoolDrum();
  int  appCoolTimer();
  bool beansInCooler();
  bool roastDrumInUse();
  void setIdleConditions(bool closeBeanDrop = true);
  void coolEnd();
  void updateMaxVFDfreq();
  void testModeChange();
  bool testModeActive( TestMode const );
  void testModePrintf( int const );
  void roasterOptionsChange();
  void logTCretries( bool const clearCount = false );
  void roastReadyCommon();
  void printLogHeader();
  Cmd::Error cmdStateChange( Kiosk::E_States const, bool const );
      // state machine event functions
  void Initialize_Event();
  void    Offline_Event();
  void      Ready_Event();
  void    Preheat_Event();
  void      Roast_Event();
  void       Cool_Event();
  void   Shutdown_Event();
  void      Error_Event();
  void    Standby_Event();
  void      Purge_Event();

  // replacing st_shutdown with a function
  // called at state exit
  void shutdownRoast();

  // kioskPreheat
  void phStartHeat();
  void phStartCool();
  void phStopCool();
  void phDone();
  void enterRoastFromPreheat();

  void sendResponse(Response* response);
  void post1( MsgType const );
  void ASTbypassTemperature();
  void ASTpreheat();
  void ASTFrontTempSensor();
  void ASTbeanLocation();
  void ASTmaintenance();
  void ASTbldcDrivers();

  void verifyMotorDriverChips();

  void confirmMCT8329aI2cAddresses();

  void constructLog();

  friend class SelfTest;
  // friend class Logger;

  friend class      ST_RESET_StateMachine; 
  friend class    ST_STANDBY_StateMachine;
  friend class ST_INITIALIZE_StateMachine;
  friend class      ST_READY_StateMachine;
  friend class    ST_PREHEAT_StateMachine;
  friend class      ST_ROAST_StateMachine;
  friend class       ST_COOL_StateMachine;
  friend class      ST_PURGE_StateMachine;

  // friend class   ST_SHUTDOWN_StateMachine;
  // friend class    ST_OFFLINE_StateMachine;
  // friend class      ST_ERROR_StateMachine;
  
  //temporary state functions for migration
  void StInitializeEntryState();
  void StInitializeMainTick();

  void StReadyEntryState();
  void StReadyMainTick();

  void StRoastEntryState();
  void StRoastMainTick();

  bool _disable_IWDG            {false};
  bool _internalWatchdogEvent   {false};
  uint32_t _rccCsrCache         {0};

};
