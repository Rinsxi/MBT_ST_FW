// ---------------------------------------------------------------------------
// kiosk.cpp
//
// Created: 8/24/2015
// ---------------------------------------------------------------------------

#include "kiosk.h"
#include <string.h>
#include <array>     // for std::array
#include <utility>   // for std::index_sequence
#include "BluLoader.h"
#include "I2cMultiplexer.h"
#include "Motor-MCT8329a.h"
#include "ST_PREHEAT_StateMachine.h"
#include "StepperGate.h"
#include "digitalOutput.h"
#include "drumAgitatorStepper.h"
#include "halHandles.h"
#include "hwPwm.h"
#include "interruptRecipients.h"
#include "errorHandler.h"
#include "log.h"
#include "nvStore.h"
#include "stmGpio.h"
#include "systemMonitor.h"
#include "interruptLog.h"
#include "modbus.h"
#include "motor.h"
#include "mainBlower.h"
#include "coolerBlower.h"
#include "motorSimple.h"
#include "main.h"

#include "adam.h"
#include "hardwareDefines.h"

// #include "SubStateMachines.h"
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

//#include "mallocstats.h"
//#include <iostream.h>

//-------------------------------------------------------------------------
//  global variables
//-------------------------------------------------------------------------

Options*              g_options             = nullptr;
NvStore*              g_nvStore             = nullptr;
ErrorHandler*         g_errorHandler        = nullptr;
SystemMonitor*        g_sysMon              = nullptr;
Log*                  g_log                 = nullptr;
InterruptRecipients*  g_interruptRecipients = nullptr;
InterruptLog*         g_interruptLog        = nullptr;

extern HalHandles* g_halHandles;  // declared in main.c

char const * const Kiosk::strStates[] = {
    "Reset",
    "Init",
    "Offline",
    "Ready",
    "Preheat",
    "Roast",
    "Cool",
    "Shutdown",
    "Error",
    "Standby",
    "Purge",
    "Invalid"
  };

char const * const Kiosk::strPreheatStatus[static_cast<size_t>(Kiosk::PreheatStatusNum)] = 
{
    "None",
    "Cooling",
    "Heating",
    "Ready",
    "Profile",
    "Hopper",
    "Drop",
    "Exit",
    "BeansInHopper",
    "TrayProblem"
};

Kiosk::Kiosk(Config *config)
: _kDeviceShutdownDelay_ms(500),
  _config(config),
  _enabled(true),     // TODO -- later change to false
  _testValue(0),
  _fwDebug(false),
  _resetProcessor(false),
  _shutDownSystem(false),
  _systemShutdownDelay_sec(0),
  _logLineCount(0),
  _dropTick(0),
  _timerUntilExitingDownS(-1),
  _previousState(ST_RESET),
  _currentState(ST_RESET),
  _osInitialize(false),
  _beanLoadComplete(false),
  _coolTickUpS(0),
  _stateTick(0),
  _osReset(false),
  _enableBackToBackRoasts(Constants::defaultBackToBackRoasts(Config::id())),
  _preCooling(false),
  _preCoolNeeded(false),
  _testMode(0),
  _roastRequestPending(false),
  _forceRoastEntry(false),
  _genericPreheat(false),
  _roastDrumBusy(false),
  _preheatTarget(0.0),
  _previousPreheatTarget(0.0),
  _roastCurveInitialFalling(false),
  _finalRoastTemp(0.0),
  _finalRoastTime(0),
  _beansCooled(false),
  _srpCount(0),
  _computedCatMaxTempC( Units::degFtoC(Constants::tempBlowerLimiterMinF(Config::id()) + 50) ),
  _roastReadyCount(0),
  _terminateRoastOnTemperature(true),
  _ct2OffCount(0),
  _logLevel(Constants::suppressRoastCurve(Config::id()) ? SUPPRESS_ROAST_CURVE : NORMAL),
  _roastSetPointIsPreheat(false),
  _heatingTick(0),
  _testAuxHeaterOnSeconds(0),
  _commandToProcessCount(0),
  _roastReadyConditions(0)
  // StateMachine(ST_MAX_STATES)
{
  //
  // Determine machine hardware and hardware version
  //
  //  NO CODE BEFORE THIS
  //
  // Cache the RCC_CSR register so we can clear the RST flags for the next reboot
  // and provide a cached version of the register for this boot only (if we don't
  // do this the IWDGRSTF would not be cleared until a power cycle and the App
  // would think every reset after the watch dog Event would be another trip
  //
  _rccCsrCache            = RCC->CSR;                             // Save the reset flags from this boot
  _internalWatchdogEvent  = __HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST); // Grab the IWDGRSTF
  __HAL_RCC_CLEAR_RESET_FLAGS();                                  // Clear all reset flags

  // Must have the timer instantiated before i2c!!!

  _delayTimer         = new DelayTimer();

  // I2C bus handle declared and intialized in main.c
  g_halHandles->i2c2BusHandle->Instance = I2C2;

  // Instantiate I2CBus for I2C2    //  Only I2C on A I/O, but also on Control
  _i2c2 = new I2CBus( "I2C2",
    g_halHandles->i2c2BusHandle,    //  the handle from above
    I2C2_SCL_PORT(),
    I2C2_SCL_PIN(),
    I2C2_SDA_PIN(),
    50000
    ); // 1 Khz clock for noise resistance           

  // I2C bus handle declared and intialized in main.c
  g_halHandles->i2c3BusHandle->Instance = I2C3;

  _i2c3 = new I2CBus( "I2C3",
    g_halHandles->i2c3BusHandle,    //  the handle from above
    I2C3_SCL_PORT(),
    I2C3_SCL_PIN(),
    I2C3_SDA_PORT(),
    I2C3_SDA_PIN()
    );                              //  100kHz defualt bus clock

  // first device for i2c2
  {
    // Board rev determination will work for all but the
    // first AIO board, i.e. rev C-1
    _aioBoard     = new BoardRev(_i2c2, I2C2NODE_VREG);
    _controlBoard = new BoardRev(_i2c3, I2C3NODE_VREG);
    _sr1Board = new Sr1BoardRev(
       GPIO::BOARD_ID0_GPIO,
       GPIO::BOARD_ID1_GPIO,
       GPIO::BOARD_ID2_GPIO,
       GPIO::BOARD_ID3_GPIO
       );

    int jumpers {Config::AIO_C_1};
    if( Subsystem::SS_OK != _aioBoard->rev(jumpers) ){  // rev only written if SS_OK
      // must look for Control board, if none, it is aio C-1
      if( Subsystem::SS_OK != _controlBoard->rev(jumpers) )
      {
        // no i2c board ID on either bus, so could be an SR1 Main Board
        _sr1Board->rev(jumpers);
      }
    }
    Config::boardRev(jumpers); // Set the board revision

    // Clean up
    delete _sr1Board;
    delete _controlBoard;
    delete _aioBoard;
  }

  // Note that all three I2C ports are the same on
  // the control board and SR1 Main Board
  if( Config::ctlBoard() || Config::sr1Bd() ){
    // I2C bus handle declared and intialized in main.c
    g_halHandles->i2c1BusHandle->Instance = I2C1;

    _i2c1 = new I2CBus( "I2C1",
      g_halHandles->i2c1BusHandle,    //  the handle from above
      I2C1_SCL_PORT(),
      I2C1_SCL_PIN(),
      I2C1_SDA_PORT(),
      I2C1_SDA_PIN(),
      4000
      );                              //  100kHz defualt bus clock
  }else{
    // V1.x boards have at most one i2c bus, i.e. I2C2
    // Since not a control board, make these bus instances null
    _i2c1 = new I2CBus();   // null I2C1 bus (not Present)
    _i2c3->notPreset();
  }

  // Hardware configuration set, any new "early" code in the constructors
  // goes here

  //ensure BLDCs don't drive on startup
  _mainBlowerDrvOff        = new DigitalOutput(GPIO::MB_DRVOFF_GPIO);
  _exhaustDrvOff           = new DigitalOutput(GPIO::EB1_DRVOFF_GPIO);
  _mainBlowerDrvOff->set();
  _exhaustDrvOff->set();

  //SubStateMachines
  _ST_Reset       =  new  ST_RESET_StateMachine(       &_eventRingBuffer,  this);
  _ST_Standby     =  new  ST_STANDBY_StateMachine(     &_eventRingBuffer,  this);
  _ST_Initialize  =  new  ST_INITIALIZE_StateMachine(  &_eventRingBuffer,  this);
  _ST_Ready       =  new  ST_READY_StateMachine(       &_eventRingBuffer,  this);
  _ST_Preheat     =  new  ST_PREHEAT_StateMachine(     &_eventRingBuffer,  this);
  _ST_Roast       =  new  ST_ROAST_StateMachine(       &_eventRingBuffer,  this);
  _ST_Cool        =  new  ST_COOL_StateMachine(        &_eventRingBuffer,  this);
  _ST_Purge       =  new  ST_PURGE_StateMachine(       &_eventRingBuffer,  this);
// _ST_Shutdown    =  new  ST_SHUTDOWN_StateMachine(    &_eventRingBuffer,  this);
// _ST_Offline     =  new  ST_OFFLINE_StateMachine(     &_eventRingBuffer,  this);
// _ST_Error       =  new  ST_ERROR_StateMachine(       &_eventRingBuffer,  this);
  //
  _logItemList    =  new  LoggerList();

  // I2C Bus initializations and instantiations


  _delayTimer         = new DelayTimer();
  FlexyStepper::SetSystemTimer((DelayTimer::time));

  // Retrieve the NvStore(d) constants
  _nvStore                       = new FlashReg();

  {
    // NvStore doesn't directly take a volatile var
    uint32_t tmpInt;
    _nvStore->read(NvStore::Int_testMode, tmpInt );
    _testMode = tmpInt;

    _options  = new Options(_nvStore);
  };
  
  _selfTest                         = new SelfTest ( this );

  MX_USART2_UART_Init();
  // utilities used by numerous modules
  g_options         = _options;    // Make this global
  g_nvStore         = _nvStore;
  g_errorHandler    = new ErrorHandler();
  _debugSerialPort  = new SerialPortAsync(SerialPortAsync::DEBUG_PORT);
  g_log             = new Log(_debugSerialPort);
  g_sysMon          = new SystemMonitor(g_log, _nvStore, _selfTest);
  g_interruptLog    = new InterruptLog();

  NotificationScheduler* notificationScheduler = new NotificationScheduler();


  updateMaxVFDfreq();    // Read altitude from nvStore and update max VFD frequencies per

  if( Config::sr1Bd() )
  {
    // SR1 Main Board rev A1 has a conflict, so can't use this
    // See RLO-322 for tracking this.
    _debugLed                      = new DigitalOutput(GPIO::SPARE1_GPIO);
  }
  else
  {
    _debugLed                      = new DigitalOutput(DigitalOutput::DEBUG_LED);
  }

  for (uint32_t i = 0; i < (sizeof(_maxDeltaT) / sizeof(_maxDeltaT[0]) ); i++ ){
    _maxDeltaT[i] = -500.0;
  }


  // optos

  // Interlocks
  _optoMainHeaterTemp = new Opto(GPIO::HTR_THERM_IN_GPIO);
  _optoMainBlower     = new Opto(GPIO::RLY_COIL_IN_GPIO);

    /* init interlock list */
  _interlock = new Interlock( true );

  // I/O Expander (control board only, but necessary only for interlocks

  if(Config::ctlBoard())
  {
    _ioExpander                             = new PCF8575( _i2c3, I2C2NODE_IOX);

    _opto[SELF_TEST_BELLY_DROP_SOL]         = new Opto( SELF_TEST_BELLY_DROP_SOL,   _ioExpander);
    _opto[SELF_TEST_SPARE_SOL_1]            = new Opto( SELF_TEST_SPARE_SOL_1,      _ioExpander);
    _opto[SELF_TEST_BEAN_LOAD_SOL]          = new Opto( SELF_TEST_BEAN_LOAD_SOL,    _ioExpander);
    _opto[SELF_TEST_SPARE_SOL_2]            = new Opto( SELF_TEST_SPARE_SOL_2,      _ioExpander);
    _opto[SELF_TEST_PNE_SOL]                = new Opto( SELF_TEST_PNE_SOL,          _ioExpander);
    _opto[SELF_TEST_SPARE_SOL_3]            = new Opto( SELF_TEST_SPARE_SOL_3,      _ioExpander);
    _opto[SELF_TEST_SPARE_SOL_4]            = new Opto( SELF_TEST_SPARE_SOL_4,      _ioExpander);
    _opto[SELF_TEST_SPARE_SOL_5]            = new Opto( SELF_TEST_SPARE_SOL_5,      _ioExpander);
    _opto[SELF_TEST_COOLER_BLWR]            = new Opto( SELF_TEST_COOLER_BLWR,      _ioExpander);
    _opto[SELF_TEST_SPARE_PWM]              = new Opto( SELF_TEST_SPARE_PWM,        _ioExpander);
    _opto[SELF_TEST_DOUT35]                 = new Opto( SELF_TEST_DOUT35,           _ioExpander);
    _opto[SELF_TEST_BL_EMAG]                = new Opto( SELF_TEST_BL_EMAG,          _ioExpander);
    _opto[SELF_TEST_CONT_HOLD]              = new Opto( SELF_TEST_CONT_HOLD,        _ioExpander);
    _opto[SELF_TEST_CONT_MOMTRY]            = new Opto( SELF_TEST_CONT_MOMTRY,      _ioExpander);

    _opto[V24_MOTOR_MONITOR]                = new Opto(V24_MOTOR_MONITOR);
    _opto[V12_MONITOR]                      = new Opto(V12_MONITOR);
  }
  else
  {
    /*
      _ioExpander and _opto[0-15] will require null guards
    */
  }


  switch( Config::boardRev() )
  {
    case Config::MAIN_BD_A1:
    case Config::MAIN_BD_C1:
    case Config::MAIN_BD_D:
    default:
      _contactorHoldFFd = new DigitalOutput( GPIO::RLY_HOLD_FFD_GPIO );
      _contactorMomentaryFFck
                        = new DigitalOutput( GPIO::RLY_MOM_FFCK_GPIO );
      _contactorCoil    = new Opto( GPIO::RLY_COIL_IN_GPIO );
      _highVoltage      = new HighVoltage( 
          HighVoltage::SR1_MainBoard, 
          _interlock,
          nullptr,    // no active read (v1 only)
          _contactorHoldFFd,
          _contactorMomentaryFFck,
          _contactorCoil );

      break;
  }


  //Temp Sensors

  {
    // I2C1 is used on the control board and the SR1 Main board for our six thermocouples
    _tcBoardI2C1  = new TcBoard( _i2c1 );

    // V2TempSensor class is still used by pyra since the hardware is the same
    _tempSensor[TempSensor::TEMP_BLWR_INLT]         = new V2TempSensor( TempSensor::TEMP_BLWR_INLT,         _tcBoardI2C1, TcBoard::J5 );
    _tempSensor[TempSensor::TEMP_FRONT_BEAN_PROBE]  = new V2TempSensor( TempSensor::TEMP_FRONT_BEAN_PROBE,  _tcBoardI2C1, TcBoard::J6 );
    _tempSensor[TempSensor::TEMP_BYPASS_EXIT]       = new V2TempSensor( TempSensor::TEMP_BYPASS_EXIT,       _tcBoardI2C1, TcBoard::J3 );
    _tempSensor[TempSensor::TEMP_DRUM_SKIN_BOTTOM]  = new V2TempSensor( TempSensor::TEMP_DRUM_SKIN_BOTTOM,  _tcBoardI2C1, TcBoard::J8 );
    _tempSensor[TempSensor::TEMP_HEATER_OUT]        = new V2TempSensor( TempSensor::TEMP_HEATER_OUT,        _tcBoardI2C1, TcBoard::J2 );
    _tempSensor[TempSensor::TEMP_BEAN_COOLER]       = new V2TempSensor( TempSensor::TEMP_BEAN_COOLER,       _tcBoardI2C1, TcBoard::J9 );

    // Keep an opbject for the tempsensors not here, but no TCboard so V2TempSensor knows to return a fixed, tell tale temperature
    // This saves having to make sure we never access the not present TCs
    _tempSensor[TempSensor::TC08]                   = new V2TempSensor( TempSensor::TC08,                   nullptr, TcBoard::J3 );
    _tempSensor[TempSensor::TEMP_CAT_OUT]           = new V2TempSensor( TempSensor::TEMP_CAT_OUT,           nullptr, TcBoard::J5 );
    _tempSensor[TempSensor::TC09]                   = new V2TempSensor( TempSensor::TC09,                   nullptr, TcBoard::J9 );
    _tempSensor[TempSensor::TC10]                   = new V2TempSensor( TempSensor::TC10,                   nullptr, TcBoard::J2 );
    _tempSensor[TempSensor::TEMP_INLET]             = new V2TempSensor( TempSensor::TEMP_INLET,             nullptr, TcBoard::J6 );
    _tempSensor[TempSensor::TC07]                   = new V2TempSensor( TempSensor::TC07,                   nullptr, TcBoard::J8 );

  }


  _roastTempSensor = _tempSensor[Constants::defaultRoastUsesRearDrumTempSensor(Config::id()) ?
    TempSensor::TEMP_DRUM_REAR : TempSensor::TEMP_FRONT_BEAN_PROBE];

  // _inputPower       = new InputPower(); InputPower is now a derivative of _acVoltage

  _iSense       = new AnalogChannel(
      "_iSense",
      ADC1,
      ADC_CLOCKPRESCALER_PCLK_DIV4,
      ADC_RESOLUTION_12B,
      ADC_CHANNEL_8,
      ADC_SAMPLETIME_15CYCLES,
      GPIO::HTR_I_ADC12_IN8
      );

  _analogChannels[int(AnalogChannels::Isense)] =  _iSense;

  _acVoltage      = new AcVoltage( _iSense, _tempSensor[TempSensor::TEMP_HEATER_OUT] );

  // The hardware PWM objects
  // This is the repurposed channel from diverter to alternate cooler blower inversion
  // _hwPwm[HwPwm::COOLER_BLOWER_ALT]       = new HwPwm(HwPwm::COOLER_BLOWER_ALT,
  //   g_halHandles->tim2PwmHandle, TIM_CHANNEL_1, TIM2_PWM_PERIOD );

  _hwPwm[HwPwm::DRUM_AGITATOR]  = new HwPwm(HwPwm::DRUM_AGITATOR,
      g_halHandles->tim2PwmHandle, TIM_CHANNEL_3, TIM2_PWM_PERIOD,
      Constants::drumAgitatorInvert(Config::id())
      );
  // The software PWM object(s)

  if( Config::sr1Bd() )
  {
    _airHeaterOutput    = new DigitalOutput( GPIO::HTR_PWM_GPIO );
  }
  else
  {
    _airHeaterOutput    = new DigitalOutput( DigitalOutput::CAT_HEATER );
  }

  _airHeaterPwm       = new SwPwm( SwPwm::AIR_OUTPUT, _airHeaterOutput, true, _acVoltage );

  /* create a heater object that manages heater related stuff */
  _heater = new Heater( *_airHeaterPwm, *_acVoltage, *_highVoltage );




  //Other low level services

  // Main Blower Control Versions
  // switch (Constants::mainBlowerVFDVersion(Config::id())){

  if( Config::sr1Bd() )
  {
    //MCT8329a driver 
    _i2cMultiplexer = new I2cMultiplexer( _i2c2);
    _i2cMultiplexer->selectChannel( I2cMultiplexer::ALL_OFF );

    if (!Config::sr1MainBdC1plus())
    {
      // if revision A
      MCT8329aI2C::connectMux(_i2cMultiplexer);
    }
    // start by ensuring i2c address config is correct
    // this function will block and require a full board power cycle if address change is triggered
    confirmMCT8329aI2cAddresses();

    MCT8329a_BldcDriver::PinList _mainBlowerPins;
    _mainBlowerPins.wake   = {StmGpio::port(GPIO::MB_PWM_TIM3_CH4),StmGpio::pin(GPIO::MB_PWM_TIM3_CH4)};
    _mainBlowerPins.drvOff = {StmGpio::port(GPIO::MB_DRVOFF_GPIO), StmGpio::pin(GPIO::MB_DRVOFF_GPIO)};
    _mainBlowerPins.nFault = {StmGpio::port(GPIO::MB_FAULTn_GPIO), StmGpio::pin(GPIO::MB_FAULTn_GPIO)};
    _mainBlowerPins.dir    = {StmGpio::port(GPIO::MB_DIR_GPIO),    StmGpio::pin(GPIO::MB_DIR_GPIO)};

    _hwPwm[HwPwm::MAIN_BLOWER] = new HwPwm(HwPwm::MAIN_BLOWER, g_halHandles->tim3PwmHandle, TIM_CHANNEL_4, TIM3_PWM_PERIOD, 2, 1000 );
    HAL_Delay(50);
    _mainBlowerBldcDriver  = new BodineMotor("mainBlowerDrvr",_i2c2, _mainBlowerPins, 0x61, _hwPwm[HwPwm::MAIN_BLOWER]);
    _bldcMotorList[static_cast<unsigned int>(Cmd::Motors::MAIN_BLOWER)] = _mainBlowerBldcDriver;
    _mainBlowerStarter     = new MCT8329a_StateMachine( "MainBlower", _mainBlowerBldcDriver, Constants::MAIN_BLOWER_STARTUP_SPEED(Config::id()), EventID::MainBlowerCrit, EventID::MainBlowerRuntime   );     
    // change address will change any driver chip at address 0x60 to the new address
    // it does nothing if the address is already set. it's critical to have the mux 
    // block the other drivers from the bus before changing the address
    // address change only takes effect after a power cycle
    // set target address sets the internal variable used to write and read to the 
    // chip

    
    
    // DigitalOutput coolerDriverOneSleep = DigitalOutput(GPIO::EB1_PWM_TIM3_CH1);
    // DigitalOutput coolerDriverTwoSleep = DigitalOutput(GPIO::EB2_PWM_TIM3_CH3);
    // coolerDriverOneSleep.reset();
    // coolerDriverTwoSleep.reset();
    // HAL_Delay(50);
    //
    // // _mainBlowerBldcDriver->changeI2cAddress(0x61);
    // _mainBlowerBldcDriver->setTargetAddress(0x61);
    if (_mainBlowerBldcDriver){
      _mainBlowerBldcDriver->SetSystemTimer(HAL_GetTick);
    }

    _mainBlower     = new MainBlower( _mainBlowerBldcDriver );

    // HAL_Delay(300);
    // _mainBlowerBldcDriver->chip_sleep();

    // _mainBlower->setSpeed(0);

    // cooler blower config
    //
    // PWM used for Delta fan or external driver
    if ( _options->includes( Options::EnablePWMdriverForExhaustBlower )
          ||Constants::coolerBlowerExternalDriverPWM( Config::id() )
          )
    {
      //delta fan
      switch( Config::boardRev() ){
        case Config::MAIN_BD_A1:
          _hwPwm[HwPwm::COOLER_BLOWER]  = new HwPwm(HwPwm::COOLER_BLOWER, g_halHandles->tim9PwmHandle, TIM_CHANNEL_1, TIM9_PWM_PERIOD, false ); // not inverted
          _coolerBlower   = new CoolerBlower( _hwPwm[HwPwm::COOLER_BLOWER], _hwPwm[HwPwm::COOLER_BLOWER_ALT], g_halHandles->tim12tachHandle, _highVoltage, nullptr);
          break;
        case Config::MAIN_BD_C1:
        default:
          g_sysMon->printf("RevC Delta Fan PWM enabled");
          _hwPwm[HwPwm::COOLER_BLOWER_ALT]  = new HwPwm(HwPwm::COOLER_BLOWER_ALT, g_halHandles->tim3PwmHandle, TIM_CHANNEL_3, TIM3_PWM_PERIOD, 0, 1000); 
          GPIO_InitTypeDef GPIO_InitStruct = {0};
          GPIO_InitStruct.Pin = StmGpio::pin(GPIO::EB2_PWM_TIM3_CH3);
          GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
          GPIO_InitStruct.Pull = GPIO_NOPULL;
          GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
          GPIO_InitStruct.Alternate = GPIO_AF2_TIM3;
          HAL_GPIO_Init(StmGpio::port(GPIO::EB2_PWM_TIM3_CH3), &GPIO_InitStruct);
          _hwPwm[HwPwm::COOLER_BLOWER_ALT]->start();

          _coolerBlower   = new CoolerBlower( _hwPwm[HwPwm::COOLER_BLOWER_ALT], _hwPwm[HwPwm::COOLER_BLOWER_ALT] , g_halHandles->tim12tachHandle, _highVoltage, nullptr);
          break;
      }
      _coolerBlower->setSpeed(0);
    }else
    { // else use bldc driver
      //Wake the chip 
      // coolerDriverOneSleep.set();
      // HAL_Delay(50);
      MCT8329a_BldcDriver::PinList _coolerBlowerPins;

      _coolerBlowerPins.wake   = {StmGpio::port(GPIO::EB1_PWM_TIM3_CH1), StmGpio::pin(GPIO::EB1_PWM_TIM3_CH1)};
      _coolerBlowerPins.drvOff = {StmGpio::port(GPIO::EB1_DRVOFF_GPIO ), StmGpio::pin(GPIO::EB1_DRVOFF_GPIO )};
      _coolerBlowerPins.nFault = {StmGpio::port(GPIO::EB1_FAULTn_GPIO ), StmGpio::pin(GPIO::EB1_FAULTn_GPIO )};
      _coolerBlowerPins.dir    = {StmGpio::port(GPIO::EB1_DIR_GPIO    ), StmGpio::pin(GPIO::EB1_DIR_GPIO    )};

      _hwPwm[HwPwm::COOLER_BLOWER]  = new HwPwm(HwPwm::COOLER_BLOWER, g_halHandles->tim3PwmHandle, TIM_CHANNEL_1, TIM3_PWM_PERIOD, 2, 1000); 
      HAL_Delay(50);
      _coolerBldc    = new CoolerMotor("exhstBlwr1Drvr", _i2c2, _coolerBlowerPins,0x60, _hwPwm[HwPwm::COOLER_BLOWER], I2cMultiplexer::Channel::CHANNEL_0);
      _bldcMotorList[static_cast<unsigned int>(Cmd::Motors::EXHAUST_BLOWER_ONE)] = _coolerBldc;

      _coolerBlowerOneStarter = new MCT8329a_StateMachine( "ExhaustBlowerOne", _coolerBldc, 1  , EventID::ExhaustBlowerCrit, EventID::ExhaustBlowerOneRuntime);


      
      if ( _options->includes( Options::UseSecondExhaustBlowerDriver ))
      {
        MCT8329a_BldcDriver::PinList _coolerBlowerTwoPins;

        _coolerBlowerTwoPins.wake   = {StmGpio::port(GPIO::EB2_PWM_TIM3_CH3), StmGpio::pin(GPIO::EB2_PWM_TIM3_CH3)};
        _coolerBlowerTwoPins.drvOff = {StmGpio::port(GPIO::EB2_DRVOFF_GPIO ), StmGpio::pin(GPIO::EB2_DRVOFF_GPIO )};
        _coolerBlowerTwoPins.nFault = {StmGpio::port(GPIO::EB2_FAULTn_GPIO ), StmGpio::pin(GPIO::EB2_FAULTn_GPIO )};
        _coolerBlowerTwoPins.dir    = {StmGpio::port(GPIO::EB2_DIR_GPIO    ), StmGpio::pin(GPIO::EB2_DIR_GPIO    )};

        _hwPwm[HwPwm::COOLER_BLOWER_ALT]  = new HwPwm(HwPwm::COOLER_BLOWER_ALT, g_halHandles->tim3PwmHandle, TIM_CHANNEL_3, TIM3_PWM_PERIOD, 2, 1000); 
        HAL_Delay(50);
        _coolerBldcTwo    = new CoolerMotor("exhstBlwr2Drvr", _i2c2, _coolerBlowerTwoPins, 0x62, _hwPwm[HwPwm::COOLER_BLOWER_ALT], I2cMultiplexer::Channel::CHANNEL_1);
        _bldcMotorList[static_cast<unsigned int>(Cmd::Motors::EXHAUST_BLOWER_TWO)] = _coolerBldcTwo;
        _coolerBlowerTwo  = new CoolerBlower( _coolerBldcTwo );
        _coolerBlowerTwoStarter = new MCT8329a_StateMachine( "ExhaustBlowerTwo", _coolerBldcTwo       , 1  , EventID::ExhaustBlowerCrit, EventID::ExhaustBlowerTwoRuntime);                                                     
      // _coolerBldc->enableI2cMotorControl();
        //


        _coolerBlower     = new CoolerBlower( _coolerBldc, _coolerBldcTwo );
      }
      else{
        _coolerBlower = new CoolerBlower(_coolerBldc);
      }
    }

  }
  else 
  {
    // Discrete system
    _hwPwm[HwPwm::MAIN_BLOWER] = new HwPwm(HwPwm::MAIN_BLOWER,
        g_halHandles->tim9PwmHandle, TIM_CHANNEL_2, TIM9_PWM_PERIOD, false );

    _mainBlower = new MainBlower( _hwPwm[HwPwm::MAIN_BLOWER] );
  }


  // host: comm channel
  MX_USART3_UART_Init();
  _hostSerialPort     = new SerialPortAsync(SerialPortAsync::HOST_PORT);
  _hostCmdParser      = new CmdParser(_hostSerialPort);
  _hostRespWriter     = new ResponseWriter(_hostSerialPort);

  // blu: comm channel
  MX_UART7_Init();
  if( Config::sr1Bd() )
  {
    _bluDrvEnable     = new DigitalOutput( GPIO::BLU_UART7_TX_ENB );
    _bluRcvDisable    = new DigitalOutput( GPIO::BLU_UART7_RX_ENBn );
  }
  else
  {
    _bluDrvEnable     = new DigitalOutput( DigitalOutput::RS485_DE7 );
    _bluRcvDisable    = new DigitalOutput( DigitalOutput::RS485_RD7 );
  }
  _bluSerialPort      = new SerialPortAsync(SerialPortAsync::BLU_PORT, _bluDrvEnable, _bluRcvDisable );
  //serial port defined up here but loader object is constructed later after tray motor object 
  //
  _roaster            = new Roaster();
  // The air heater loop is a simple pid loop. It takes the cat heater loop temperature
  // request and sets the heater power through a software pwm. There are two limiters
  // on this, one is a maximum temperature setting and the other is a maximum power
  // setting.

  _airDeltaAverage      = new DeltaAverage(
                                Constants::averageHistorySize(Config::id()),
                                Constants::averageFilterSize(Config::id())
                                );

   _airController      = new Controller(PID::AIR_CONTROLLER,
                                PID::PROPORTIONAL,
                                _tempSensor[TempSensor::TEMP_HEATER_OUT],
                                _airHeaterPwm,
                                Constants::AIR_PID_Kp(Config::id()),
                                Constants::AIR_PID_Ki(Config::id()),
                                Constants::AIR_PID_Kd(Config::id()),
                                _airDeltaAverage,
                                Units::degFtoC(Constants::tempPreheatMaxAirDefaultF(Config::id()))
        );
  _airController->setMaxDutyCycle(1000);


  // The strap heaters are used to boost the drum skin temperature up when commanded.
  // The heaters are driven by SSR's.
  // TODO: do they require H/W PWM's or can these be S/W driven?

  _blowerDeltaAverage = new DeltaAverage(
                                Constants::averageHistorySize(Config::id()),
                                Constants::averageFilterSize(Config::id())
                                );

  _blowerLimiter      = new Limiter(PID::BLOWER_LIMITER,
                              PID::PROPORTIONAL,
                              _tempSensor[TempSensor::TEMP_BLWR_INLT],
                              _airController,
                              Constants::BLOWER_PID_Kp(Config::id()),
                              Constants::BLOWER_PID_Ki(Config::id()),
                              Constants::BLOWER_PID_Kd(Config::id()),
                              _blowerDeltaAverage,
                              Units::degFtoC(Constants::tempBlowerLimiterMinF(Config::id())),
                              Units::degFtoC(Constants::tempBlowerLimiterMaxF(Config::id()))
      );

  _inletPID = _blowerLimiter;

  // The roast limiter uses the VFD to control roast termperature. This PID
  // drives the VFD directly
  //

  _roastDeltaAverage  = new DeltaAverage(
                                Constants::averageHistorySize(Config::id()),
                                Constants::averageFilterSize(Config::id())
                                );

  _roastLimiter       = new Limiter(PID::ROAST_LIMITER,
                              PID::PROPORTIONAL,
                              _roastTempSensor,
                              nullptr , nullptr, nullptr,
                              Constants::ROAST_PID_Kp(Config::id()),
                              Constants::ROAST_PID_Ki(Config::id()),
                              Constants::ROAST_PID_Kd(Config::id()),
                              _roaster,
                              _roastDeltaAverage,
                              0.0,
                              Units::degFtoC(Constants::tempMaxRoastF(Config::id()))
      );
  _roastLimiter->setCoefficients(_preheatCoefficients[0], _preheatCoefficients[1]);



  _pids[PID::ROAST_LIMITER]   = _roastLimiter;
  _pids[PID::AIR_CONTROLLER]  = _airController;
  _pids[PID::BLOWER_LIMITER]  = _blowerLimiter;

  // for the api access to the different types of pid's


  _autoControl  = new AutoControl(_roastLimiter);

  //
  // Bean Exit Instatiation
  //
  // initialize all bean stepper gate direction pins and keep them low
  // direction control is done through SPI but direction pins must be stable
  if( Config::sr1Bd() ){
     _beanLoadDirPin       = new DigitalOutput(GPIO::BL_DIR_GPIO);
     _bypassDirPin         = new DigitalOutput(GPIO::BYP_DIR_GPIO);
     _bluCoolingTrayDirPin = new DigitalOutput(GPIO::BLU_DIR_GPIO);
     _beanSlideDirPin      = new DigitalOutput(GPIO::BS_DIR_GPIO);
     _drumAgitatorDirPin   = new DigitalOutput(GPIO::AG_DIR_GPIO);

     static DigitalOutput * test_f6 = new DigitalOutput(GPIO::PF6);
     static DigitalOutput * test_f7 = new DigitalOutput(GPIO::PF7);

     test_f6->reset();
     test_f7->reset();

     _beanLoadDirPin->      set();
     _bypassDirPin->        set();       
     _bluCoolingTrayDirPin->set();
     _beanSlideDirPin->     set();     
     _drumAgitatorDirPin->  set();

    if ( Config::sr1MainBdC1plus() ){
      // Activate 48V fans
      _systemCoolingFan1 = new DigitalOutput(GPIO::CF_48V1_ENA_GPIO,true,false,DigitalOutput::OUTPUT_PUSH_PULL);
      _systemCoolingFan2 = new DigitalOutput(GPIO::CF_48V2_ENA_GPIO,true,false,DigitalOutput::OUTPUT_PUSH_PULL);
      _systemCoolingFan3 = new DigitalOutput(GPIO::CF_48V3_ENA_GPIO,true,false,DigitalOutput::OUTPUT_PUSH_PULL);
      _systemCoolingFan4 = new DigitalOutput(GPIO::CF_24V_ENA_GPIO,true,false,DigitalOutput::OUTPUT_PUSH_PULL);
      
      _coolingBoosterFan = new DigitalOutput(GPIO::PP_PWM_TIM8_CH1);

      _systemCoolingFan1->enable();
      _systemCoolingFan2->disable();//Disable fan2 along with fan3, for time being as there is a short circuit issue in PCB
      _systemCoolingFan3->disable();//This is the booster fan
      _systemCoolingFan4->enable(); // This is the 24V fan

      _coolingBoosterFan->set();
    }
  }



  if( Config::sr1Bd() )
  {
    _trayIsPresent     = new Opto(GPIO::COOLING_SEALED_GPIO);
    _bucketIsPresent   = new Opto(GPIO::BLU_BUCKET_LATCH_PRSNT_GPIO);
    _chaffCanIsPresent = new Opto(GPIO::CHAFF_GPIO);
  }
  else
  {
    _trayIsPresent = new Opto(Opto::OPTO_3);
    /* _bucketIsPresent and _chaffCanIsPresent are nullptrs in this case */
  }

  _tray         = new CoolingTray(_trayIsPresent, Constants::coolingTrayPresentIsTrue(Config::id()), _bucketIsPresent, Constants::bucketPresentIsTrue(Config::id()));

  if( Config::sr1Bd() )
  {
    static DRV8462SPI::TI_SPI_other_pins_list bluCoolingTrayPins;
    bluCoolingTrayPins.chipSelect = {StmGpio::port(GPIO::BLU_SPI3_NCS5n)    , StmGpio::pin(GPIO::BLU_SPI3_NCS5n)    };
    bluCoolingTrayPins.nSleep     = {StmGpio::port(GPIO::BLU_SLEEPn_GPIO)   , StmGpio::pin(GPIO::BLU_SLEEPn_GPIO)   };
    bluCoolingTrayPins.nFault     = {StmGpio::port(GPIO::BLU_FAULTn_GPIO)   , StmGpio::pin(GPIO::BLU_FAULTn_GPIO)   };
    bluCoolingTrayPins.enable     = {StmGpio::port(GPIO::BLU_ENABLE_GPIO)   , StmGpio::pin(GPIO::BLU_ENABLE_GPIO)   };
    bluCoolingTrayPins.step       = {StmGpio::port(GPIO::BLU_STEP_TIM14_CH1), StmGpio::pin(GPIO::BLU_STEP_TIM14_CH1)};

    _bluCoolingTrayMotorDriver = new DRV8462_StepperDriver( g_halHandles->spi3BusHandle, bluCoolingTrayPins);
    // _bluCoolingTrayMotorDriver->disableSPIStep();
    _bluCoolingTrayMotorDriver->enableSPIStep();
    _bluCoolingTrayStepperGate = new BluCoolingTray( _bluCoolingTrayMotorDriver, StmGpio::port(GPIO::BLU_COOLING_TRAY_CLOSED_GPIO), \
                                                                                 StmGpio::pin(GPIO::BLU_COOLING_TRAY_CLOSED_GPIO), \
                                                                                 StmGpio::port(GPIO::BLU_COOL_ASSY_PRSNTn_GPIO),  \
                                                                                 StmGpio::pin(GPIO::BLU_COOL_ASSY_PRSNTn_GPIO),  \
                                                                                 &MainEventManager, \
                                                                                 g_sysMon, \
                                                                                 this->_tray);
    _bluCoolingTrayStepperGate->execOK(BluCoolingTray::INIT);
    _bluCoolingTrayStepperGate->runStateMachine();
  }
  else
  {
    /*  _bluCoolingTrayMotorDriver and _bluCoolingTrayStepperGate are nullptrs in this case */
  }

  // BLU loader object takes reference to blucoolingtray object, can handle nullptr if object doesn't exist
  //_bluLoader object requires injection of millisecond timer function, HAL_GetTick works
  _bluLoader           = new BluLoader( _bluSerialPort, &MainEventManager, HAL_GetTick, _bluCoolingTrayStepperGate );

  if( Config::sr1Bd() )
  {
    static DRV8462SPI::TI_SPI_other_pins_list bypassPins;
    bypassPins.chipSelect = {StmGpio::port(GPIO::BYP_SPI3_NCS3n)    , StmGpio::pin(GPIO::BYP_SPI3_NCS3n)    };
    bypassPins.nSleep     = {StmGpio::port(GPIO::BYP_SLEEPn_GPIO)   , StmGpio::pin(GPIO::BYP_SLEEPn_GPIO)   };
    bypassPins.nFault     = {StmGpio::port(GPIO::BYP_FAULTn_GPIO)   , StmGpio::pin(GPIO::BYP_FAULTn_GPIO)   };
    bypassPins.enable     = {StmGpio::port(GPIO::BYP_ENABLE_GPIO)   , StmGpio::pin(GPIO::BYP_ENABLE_GPIO)   };
    bypassPins.step       = {StmGpio::port(GPIO::BYP_STEP_GPIO)     , StmGpio::pin(GPIO::BYP_STEP_GPIO)     };
    
    _heaterBypassMotorDriver = new DRV8462_StepperDriver( g_halHandles->spi3BusHandle, bypassPins );
    _heaterBypassMotorDriver->enableSPIStep();
    // _heaterBypassMotorDriver->disableSPIStep();
    _heaterBypassStepperGate = new HeaterBypassStepperGate( _heaterBypassMotorDriver );
    // _heaterBypassStepperGate->setHoldingMode(true);
    _bypass                 = new DrumBypassStepper("Sr1Bypass", _heaterBypassStepperGate );

    _bypass->init( Bypass::PowerUp );
    g_sysMon->printf("initialized Sr1 Bypass stepper \r\n");
  }
  else if(Constants::Bypass_v2_PyraOnOffStepper == Constants::bypassHwVersion( Config::id() ))
  {
    char * const name = "BypassEvtOnOff";
    g_sysMon->printf("%s: Instantiating\r", name);
    _bypassDigitalOutput    = new DigitalOutput( DigitalOutput::DIGITAL_OUTPUT_10, false ); // low assertive
    _bypass                 = new BypassEvt(
        name,
        _bypassDigitalOutput
        );
    _bypass->logLevel( 0 ); // no logging now that it has been tested
  }else
  {
    // _bypass object will exist, but not be present nor enabled
    _bypass                 = new BypassEvt();
  }
  //
  // Bean Load Instatiation
  //
  {
    BeanLoad::TYPE type = BeanLoad::TYPE(Constants::beanLoadVersionNr(Config::id()));
    switch( type ){

      case BeanLoad::V6_PYRA_STEPPER:
        _beanLoadOpenMain          = new DigitalOutput( DigitalOutput::DIGITAL_OUTPUT_28, false );
        _beanLoad     = new BeanLoad( type,
                          _beanLoadOpenMain  // same as V4/5
                          );
        break;
      case BeanLoad::V7_SR1_MAIN_BOARD_STEPPER:
      {      
          static DRV8462SPI::TI_SPI_other_pins_list beanLoadPins;
          beanLoadPins.chipSelect = {StmGpio::port(GPIO::BL_SPI3_NCS1n)    , StmGpio::pin(GPIO::BL_SPI3_NCS1n)    };
          beanLoadPins.nSleep     = {StmGpio::port(GPIO::BL_SLEEPn_GPIO)   , StmGpio::pin(GPIO::BL_SLEEPn_GPIO)   };
          beanLoadPins.nFault     = {StmGpio::port(GPIO::BL_FAULTn_GPIO)   , StmGpio::pin(GPIO::BL_FAULTn_GPIO)   };
          beanLoadPins.enable     = {StmGpio::port(GPIO::BL_ENABLE_GPIO)   , StmGpio::pin(GPIO::BL_ENABLE_GPIO)   };
          beanLoadPins.step       = {StmGpio::port(GPIO::BL_STEP_TIM10_CH1), StmGpio::pin(GPIO::BL_STEP_TIM10_CH1)};

          _beanLoadMotorDriver = new DRV8462_StepperDriver( g_halHandles->spi3BusHandle, beanLoadPins );
          // _beanLoadMotorDriver->enableSPIStep();
          _beanLoadMotorDriver->disableSPIStep();
          _beanLoadStepperGate = new BeanLoadStepperGate( _beanLoadMotorDriver );
          _beanLoad     = new BeanLoad( _beanLoadStepperGate );
          _beanLoad->execOK(BeanGate::INIT);
          g_sysMon->printf("initialized Sr1 BeanLoad stepper \r\n");
      }
        break;
      default:
        _beanLoad   = new BeanLoad( BeanLoad::UNKNOWN );
        break;
    }
  }

  {
    BeanDrop::TYPE type = BeanDrop::TYPE(Constants::beanDropVersionNr(Config::id()));
    switch( type ){
        case BeanDrop::V8_SR1_MAIN_BOARD_STEPPER:
        {      
            static DRV8462SPI::TI_SPI_other_pins_list beanSlidePins;
            beanSlidePins.chipSelect = {StmGpio::port(GPIO::BS_SPI3_NCS2n)    , StmGpio::pin(GPIO::BS_SPI3_NCS2n)    };
            beanSlidePins.nSleep     = {StmGpio::port(GPIO::BS_SLEEPn_GPIO)   , StmGpio::pin(GPIO::BS_SLEEPn_GPIO)   };
            beanSlidePins.nFault     = {StmGpio::port(GPIO::BS_FAULTn_GPIO)   , StmGpio::pin(GPIO::BS_FAULTn_GPIO)   };
            beanSlidePins.enable     = {StmGpio::port(GPIO::BS_ENABLE_GPIO)   , StmGpio::pin(GPIO::BS_ENABLE_GPIO)   };
            beanSlidePins.step       = {StmGpio::port(GPIO::BS_STEP_TIM11_CH1), StmGpio::pin(GPIO::BS_STEP_TIM11_CH1)};

            _beanSlideMotorDriver = new DRV8462_StepperDriver( g_halHandles->spi3BusHandle, beanSlidePins );
            // _beanSlideMotorDriver->enableSPIStep();
            _beanSlideMotorDriver->disableSPIStep();
            _beanSlideStepperGate = new BeanSlideStepperGate( _beanSlideMotorDriver );
            _beanDrop     = new BeanDrop( _beanSlideStepperGate );
            _beanDrop->execOK(BeanGate::INIT);
            g_sysMon->printf("initialized Sr1 BeanDrop stepper \r\n");
        }
          break;
        case BeanDrop::V7_PYRA_EVT:
          _beanDropOpenValve  = new DigitalOutput( DigitalOutput::DIGITAL_OUTPUT_16, false);
          _beanDrop     = new BeanDrop(
              type,
              _beanDropOpenValve,
              nullptr,
              _tempSensor[TempSensor::TEMP_BEAN_COOLER]
              );
          break;
        default:
          _beanDrop     = new BeanDrop( BeanDrop::UNKNOWN );
          break;
    }
  }



  if(true)
  {
    // just see that the ADC is doing something (and provid debugger access)

    HAL_StatusTypeDef status;

    status = _iSense->start();
    if( HAL_OK != status )
    {
      g_sysMon->printf( "%s->start() 1st: HAL_Status = %d\r", _iSense->name(), status );
    }
    int val {5555};
    status = _iSense->read(val);
    g_sysMon->printf( "%s->read() 1st: HAL_Status = %d, val = %d\r", _iSense->name(), status, val );
  }

  _statsDrop          = new Stats();
  _statsRoast         = new Stats();
  _statsBlowerEffort  = new Stats();

  if( Config::ctlBoard() ){
    _inletInflection = new Inflection( 0.1, 15 );
  }

  if( Config::pyraHW() )
  {
    _drumTempInflection = new Inflection( 0.2, 5 );
  }
  else
  {
    _drumTempInflection = new Inflection( Constants::turnAroundThresholdC(Config::id()), Constants::timedInitialFallingSeconds(Config::id()));
  };

  if( not (Config::ctlBoard() || Config::sr1Bd()) ){
    _testSync  = new DigitalOutput( DigitalOutput::DIGITAL_OUTPUT_3 ); // active hi, initially deasserted
  }else
  {
    if( Config::ctlBdDplus() )
    {
      _testSync  = new DigitalOutput( DigitalOutput::TEST_SYNC ); // active hi, initially deasserted
    }else
    {
      _testSync  = nullptr;
    }
  }

  if( Config::ctlBdDplus() )
  {
    _ioExpander  = new PCF8575( _i2c3, I2C2NODE_IOX);
  }

  // Drum Agitator Control Versions
  if( Config::sr1Bd() )
  {
    static DRV8711SPI::TI_SPI_other_pins_list drumAgPins;

    drumAgPins.nSleep     = {StmGpio::port(GPIO::AG_SLEEP_GPIO),StmGpio::pin(GPIO::AG_SLEEP_GPIO)};
    drumAgPins.nFault     = {StmGpio::port(GPIO::AG_FAULT_GPIO),StmGpio::pin(GPIO::AG_FAULT_GPIO)};
    drumAgPins.step       = {StmGpio::port(GPIO::AG_STEP_TIM13_CH1), StmGpio::pin(GPIO::AG_STEP_TIM13_CH1)};
    if( Config::sr1MainBdC1plus() ){
      MX_SPI4_Init();
      drumAgPins.chipSelect = {StmGpio::port(GPIO::AG_SPI4_NCS1n),StmGpio::pin(GPIO::AG_SPI4_NCS1n)};
      _drumAgitatorDriver = new DRV8711_StepperDriver(g_halHandles->spi4BusHandle, drumAgPins, true);//use pwm signal to step
    }else{
      drumAgPins.chipSelect = {StmGpio::port(GPIO::AG_SPI3_NCS4n),StmGpio::pin(GPIO::AG_SPI3_NCS4n)};
      _drumAgitatorDriver = new DRV8711_StepperDriver(g_halHandles->spi3BusHandle, drumAgPins, true);//use pwm signal to step
    }

    HwPwm * drumAgStepPwm = new HwPwm(
      HwPwm::DRUM_AGITATOR,
      g_halHandles->tim13DrumAgitatorHandle,
      TIM_CHANNEL_1,
      DrumAgitatorStepper::RampStartPeriod,
      false);

    switch (Constants::drumAgitatorISenseVal(Config::id())){
      case int(DrumAgitatorStepper::ISense::R_30_mOhm):
        _drumAgitator = new DrumAgitatorStepper(_drumAgitatorDriver, DrumAgitatorStepper::ISense::R_30_mOhm, drumAgStepPwm);
        break;

      case int(DrumAgitatorStepper::ISense::R_100_mOhm):
        _drumAgitator = new DrumAgitatorStepper(_drumAgitatorDriver, DrumAgitatorStepper::ISense::R_100_mOhm, drumAgStepPwm);
        break;
      default:
      {
        //!TODO: add default case
      }
    }
    drumAgStepPwm->setFrequency(DrumAgitatorStepper::RampStartPeriod);


    _electronicsCoolingFan = new DigitalOutput( GPIO::CF_12V_ENA_GPIO );
    _electronicsCoolingFan->on();

    g_sysMon->printf("SR1 DRV-8711 DrumAgitator stepper configured \r");
  }

  // Document our reset


  g_sysMon->printf( "IWDG RSTF = %d, RCC_CSR = 0x%08x\r", _internalWatchdogEvent, _rccCsrCache);

  // Confirm modulo math is correct for this compiler and uint32_t variables
  // Crucial for the DelayTimer::delay_us()
  {
    uint32_t a {0x00000010};
    uint32_t b {0xfffffff0};
    uint32_t c = a - b;
    g_sysMon->printf("Modulo math check a=0x%0x - b=0x%0x = 0x%0x", a, b, c );

    if( 0x20 == c )
    {
      g_sysMon->printf(" pass\r"); 
    }else
    {
      g_sysMon->printf(" ***FAIL***\r");
    };
  };



  // set up interrupt recipients
  //   the struct must be populated _before_ assigning it to global pointer
  //
  // Note, the unused ones get a nullptr, this needs to be managed in the ir functions
  InterruptRecipients* ir = new InterruptRecipients;
  ir->hostPort            = _hostSerialPort;    // uart2
  ir->debugPort           = _debugSerialPort;   // uart3
  ir->bluPort             = _bluSerialPort;     // uart7
  ir->blower              = _blowerLimiter;
  ir->air                 = _airController;
  ir->roast               = _roastLimiter;
  ir->airPWM              = _airHeaterPwm;
  ir->coolerBlower        = _coolerBlower;

  ir->notificationScheduler = notificationScheduler;
  g_interruptRecipients = ir;

  // next-to-final step -- enable the 'one msec' timer.  It drives the servos,
  //   the PC watchdog, and the timeout manager.  Thus all of these modules
  //   need to have been initialized before we turn on the timer.  The
  //   'g_interruptRecipients' structure also needs to have already been set up.
  HAL_StatusTypeDef status;
  status = HAL_TIM_Base_Start_IT(g_halHandles->oneMsecTimerHandle);
  if (status != HAL_OK) {
    g_errorHandler->registerError(ErrorHandler::HAL_ERROR_STARTING_TIMER,
                                  __FILE__, __LINE__);
  }

  constructLog();
}


int Kiosk::initializeMotorPower() {
  int rcode = 0;
  g_sysMon->printf("--> Initializing Motor Power\r");
  logVersion();
  logHeapWatermark();

  if( not testModeActive( BypassDisable ) ){
    _bypass->init( Bypass::PowerUp );
  }

  return rcode;
}

void Kiosk::run() {
  //bool toggle = false;
  //__iar_dlmalloc_stats();
  uint32_t nowTime = _delayTimer->time();
  // uint32_t commMbTime = nowTime + 1200;
  uint32_t v2TempTime = nowTime + 1300;
  uint32_t uiTime = nowTime + 50;
  uint32_t ledTime = nowTime + 75;
  uint32_t pollTime = nowTime + 500;
  uint32_t bluPollTime = nowTime + 600;
  uint32_t logTime = nowTime + 700;
  uint32_t coolerBlowerPollTime = nowTime + 135;
  uint32_t drumAgStallPollTime = nowTime;
  uint32_t acVoltagePollTime = nowTime + 55;
  uint32_t _highVoltagePollTime = nowTime + 85;
  uint32_t heaterPollTime = nowTime + 55;

  // const uint32_t commMbPeriod = 1250 * DelayTimer::One_msec();
  const uint32_t v2TempPeriod = (250 / TempSensor::NUM_TEMP_INPUTS) * DelayTimer::One_msec();
  const uint32_t uiPeriod = 100 * DelayTimer::One_msec();
  const uint32_t ledPeriod = 250 * DelayTimer::One_msec();
  const uint32_t pollPeriod = 1000 * DelayTimer::One_msec();
  const uint32_t bluPollPeriod = 500 * DelayTimer::One_msec();
  const uint32_t logPeriod = 1000 * DelayTimer::One_msec();
  const uint32_t bypassPollPeriod = _bypass->pollPeriod_ms() * DelayTimer::One_msec();
  const uint32_t coolerBlowerPollPeriod = CoolerBlower::PollTaskPeriod_ms() * DelayTimer::One_msec();
  const uint32_t drumAgStallMonitorPeriod = 100 * DelayTimer::One_msec();

  // program main loop
  //
  // Start the watch dog
  //
  MX_IWDG_Init();

  if(_enableMemoryProtectionUnit)
  {
    enableMemoryProtectionUnit();
  }

  while (true) {

    // Service the watch dog each loop
    if( not _disable_IWDG )
    {
      __HAL_IWDG_RELOAD_COUNTER(g_halHandles->iwdgHandle);
    };

    // process new command if available
    this->commRxTask();   // includes xxComms time slices

    // periodic timer poll
    nowTime = _delayTimer->time();
    
    this->runHSM(nowTime);

    
    if ( this->_bluCoolingTrayStepperGate != nullptr )
    {
      this->_bluCoolingTrayStepperGate->runStateMachine();
    }

    if(_coolerBlowerOneStarter != nullptr)
    {
      _coolerBlowerOneStarter->run(EventManager::Event::NO_EVENT, nowTime);
    }
    if(_coolerBlowerTwoStarter != nullptr)
    {
      _coolerBlowerTwoStarter->run(EventManager::Event::NO_EVENT, nowTime);
    }
    if(_mainBlowerStarter != nullptr)
    {
      _mainBlowerStarter->run(EventManager::Event::NO_EVENT, nowTime);
    }
    // cooler blower temporarily for main and ctrl boards
    if ((nowTime - coolerBlowerPollTime) >= coolerBlowerPollPeriod)
    {
      coolerBlowerPollTime = nowTime;
      if( _coolerBlower ){ _coolerBlower->pollTask(); };
    }

    if ((nowTime - acVoltagePollTime) >= AcVoltage::PollPeriod_us)
    {
      acVoltagePollTime = nowTime;
      if( _acVoltage != nullptr )
      {
         _acVoltage->pollTask();
      }
    }

    if( (nowTime - _highVoltagePollTime) >= HighVoltage::_pollPeriodUs )
    {
      _highVoltagePollTime = nowTime;
      if( _highVoltage )
      {
        // Poll and check for the system in standby, since it can occur from external conditions
        _highVoltage->pollTask();
        if(_highVoltage->state() == HighVoltage::Standby )
        {
          if(_currentState != Kiosk::ST_STANDBY)
          {
            Standby_Event(); 
          }
        }
      }
    }

    if ((nowTime - heaterPollTime) >= Heater::_pollPeriodUs)
    {
      heaterPollTime = nowTime;
      if( _heater ){ _heater->pollTask(); };
    }

    if ((nowTime - drumAgStallPollTime) >= drumAgStallMonitorPeriod)
    {
      drumAgStallPollTime = nowTime;
      if(_drumAgitator != nullptr)
      {
        _drumAgitator->pollTask();
      }
    }

    if ( (nowTime - v2TempTime) >= v2TempPeriod)
    {
      v2TempTime = nowTime;
      V2TempSensor::pollTask(int(this->state())); // for reset control and max temp by state
    }

    if ((nowTime - uiTime) >= uiPeriod)
    {
      uiTime = nowTime;
      this->uiTask();
    }
    
    if ((nowTime - pollTime) >= pollPeriod)
    {
      pollTime = nowTime;
      this->statePollTask();
      //coolBeans used to be called here, now it is managed in runHSM
      if(_mainBlower != nullptr)
      {
        _mainBlower->pollTask();
      }

      if(_interlock != nullptr)
      {
        _interlock->pollTask(_mainBlowerStarter ? _mainBlowerStarter->motorRunningAndStable() : false);
      }

      if(this->_beanLoad != nullptr)
      {
        this->_beanLoad->pollTask();
      }

      if(this->_tray != nullptr)
      {
        this->_tray->pollTask();  
      }
      
      if(_drumAgitator != nullptr)
      {
        _drumAgitator->pollTask();
        _drumAgitator->selfTest();
      }

      //add drv8462 stepper gate self tests to poll task
      if(_beanLoadStepperGate != nullptr)
      {
        _beanLoadStepperGate->faultTest(EventID::BeanLoadMotorFault);
      }
      if(_beanSlideStepperGate != nullptr)
      {
        _beanSlideStepperGate->faultTest(EventID::BeanSlideMotorFault);
      }
      if(_heaterBypassStepperGate != nullptr)
      {
        _heaterBypassStepperGate->faultTest(EventID::HeaterBypassMotorFault);
      }
      if(_bluCoolingTrayStepperGate != nullptr)
      {
        _bluCoolingTrayStepperGate->faultTest(EventID::BluCoolingTrayMotorFault);
      }
    }

    if ((nowTime - bluPollTime) >= bluPollPeriod)
    {
      bluPollTime = nowTime;
      if(this->_bluLoader != nullptr)
      {
        // bluLoader pollTask sends blu command to get weight
        this->_bluLoader->pollTask();
      }
    }

    if ((nowTime - logTime) >= logPeriod)
    {
      logTime = nowTime;
      this->stateLogTask();
      // this->readTcStatusRegisters(); //move status register check to same place as temp check
    }

    if ((nowTime - ledTime) >= ledPeriod)
    {
      ledTime = nowTime;
      this->hbTask();
    }

    if(this->_beanDrop != nullptr)
    {
      // time slice handled in tasks
      this->_beanDrop->pollTask();
    }
    
    if (_resetProcessor)
    {
      this->resetProcessor();
    }
    if (_shutDownSystem)
    {
      this->shutDownSystem();
    }

  }
}

void Kiosk::confirmMCT8329aI2cAddresses(){
  //run this before initializing any 8329 chips to avoid overwriting PWM chip configuration
  
  DigitalOutput mainBlowerSleep      = DigitalOutput(GPIO::MB_PWM_TIM3_CH4);
  DigitalOutput coolerDriverOneSleep = DigitalOutput(GPIO::EB1_PWM_TIM3_CH1);
  DigitalOutput coolerDriverTwoSleep = DigitalOutput(GPIO::EB2_PWM_TIM3_CH3);

  DigitalOutput mainBlowerDrvOff      = DigitalOutput(GPIO::MB_DRVOFF_GPIO);
  DigitalOutput coolerDriverOneDrvOff = DigitalOutput(GPIO::EB1_DRVOFF_GPIO);
  DigitalOutput coolerDriverTwoDrvOff = DigitalOutput(GPIO::EB2_DRVOFF_GPIO);

       mainBlowerDrvOff.set();
  coolerDriverOneDrvOff.set();
  coolerDriverTwoDrvOff.set(); 



  mainBlowerSleep.set();
  coolerDriverOneSleep.set();
  coolerDriverTwoSleep.set();

  // MCT8329a_BldcDriver::PinList coolerBlowerPins;
  //
  // coolerBlowerPins.wake   = {StmGpio::port(GPIO::EB1_PWM_TIM3_CH1), StmGpio::pin(GPIO::EB1_PWM_TIM3_CH1)};
  // coolerBlowerPins.drvOff = {StmGpio::port(GPIO::EB1_DRVOFF_GPIO ), StmGpio::pin(GPIO::EB1_DRVOFF_GPIO )};
  // coolerBlowerPins.nFault = {StmGpio::port(GPIO::EB1_FAULTn_GPIO ), StmGpio::pin(GPIO::EB1_FAULTn_GPIO )};
  // coolerBlowerPins.dir    = {StmGpio::port(GPIO::EB1_DIR_GPIO    ), StmGpio::pin(GPIO::EB1_DIR_GPIO    )};
  //
  // CoolerMotor * coolerBldc = new CoolerMotor(_i2c2, coolerBlowerPins,0x60, nullptr , I2cMultiplexer::Channel::CHANNEL_0);


  MCT8329aI2C testDriver = MCT8329aI2C(_i2c2);
  testDriver.setMuxChannel(I2cMultiplexer::CHANNEL_0);

  HAL_Delay(100);
  if(testDriver.deviceAtAddress(0x60)){
    g_sysMon->printf("Device detected at 0x60\r");
  }

  HAL_Delay(100);
  if(testDriver.deviceAtAddress(0x61)){
    g_sysMon->printf("Device detected at 0x61\r");
  }
  testDriver.setMuxChannel(I2cMultiplexer::CHANNEL_1);
  HAL_Delay(100);
  if(testDriver.deviceAtAddress(0x62)){
    g_sysMon->printf("Device detected at 0x62\r");
  }
  //then sleep all chips to check one at a time

  int addressChangeCount = 0;

  // testDriver.setMuxChannel(I2cMultiplexer::CHANNEL_0);
  // HAL_Delay(100);
  // testDriver.enableSleepMode(0x60);
  // testDriver.enableSleepMode(0x61);
  // testDriver.setMuxChannel(I2cMultiplexer::CHANNEL_1);
  // HAL_Delay(100);
  // testDriver.enableSleepMode(0x60);
  // testDriver.enableSleepMode(0x62);
  // HAL_Delay(100);
  mainBlowerSleep.reset();
  coolerDriverOneSleep.reset();
  coolerDriverTwoSleep.reset();
  int sleepRetryCount = 0;
  HAL_Delay(300);
  while(testDriver.deviceAtAddress(0x60) || testDriver.deviceAtAddress(0x61) || testDriver.deviceAtAddress(0x62)){
      mainBlowerSleep.set();
      coolerDriverOneSleep.set();
      coolerDriverTwoSleep.set();
      HAL_Delay(500);
      testDriver.enableSleepMode(0x60);
      testDriver.enableSleepMode(0x61);
      testDriver.enableSleepMode(0x62);
      HAL_Delay(500);
      mainBlowerSleep.reset();
      coolerDriverOneSleep.reset();
      coolerDriverTwoSleep.reset();
      HAL_Delay(500);
      sleepRetryCount++;
      g_sysMon->printf("Startup configuration failure, Bldc driver chips won't sleep \r");
      if( sleepRetryCount > 3){
        g_sysMon->printf("sleep retry countr exceeded, hope the rest of the configuration fixes the issue");
        break;
      }
  }

  mainBlowerSleep.set();
  HAL_Delay(300);
  if(testDriver.deviceAtAddress(0x61)){
    g_sysMon->printf("main blower detected at 0x61\r");
  }
  else{
    if(testDriver.deviceAtAddress(0x60)){
      testDriver.changeI2cAddress(0x60, 0x61);

      g_sysMon->printf("Changing mainBlower address from 0x60 to 0x61\r");
      addressChangeCount++;
    }
    if(testDriver.deviceAtAddress(0x62)){
      testDriver.changeI2cAddress(0x62, 0x61);

      g_sysMon->printf("Changing mainBlower address from 0x62 to 0x61 \r");
      addressChangeCount++;
    }
  }

  mainBlowerSleep.reset();
  coolerDriverOneSleep.set();
  coolerDriverTwoSleep.reset();
  testDriver.setMuxChannel(I2cMultiplexer::CHANNEL_0);
  HAL_Delay(500);

  if(testDriver.deviceAtAddress(0x60)){
    g_sysMon->printf("exhaust 1 detected at 0x60\r");
  }
  else{
    if(testDriver.deviceAtAddress(0x61)){
      testDriver.changeI2cAddress(0x61, 0x60);
      g_sysMon->printf("Changing exhaustBlowerOne address from 0x61 to 0x60 \r");
      addressChangeCount++;
    }
    if(testDriver.deviceAtAddress(0x62)){
      testDriver.changeI2cAddress(0x62, 0x60);
      g_sysMon->printf("Changing exhaustBlowerOne address from 0x62 to 0x60 \r");
      addressChangeCount++;
    }
  }

  mainBlowerSleep.reset();
  coolerDriverOneSleep.reset();
  coolerDriverTwoSleep.set();
  testDriver.setMuxChannel(I2cMultiplexer::CHANNEL_1);
  HAL_Delay(500);

  if(testDriver.deviceAtAddress(0x62)){
    g_sysMon->printf("exhaust 2 detected at 0x60\r");
  }
  else{
    if(testDriver.deviceAtAddress(0x60)){
      testDriver.changeI2cAddress(0x60, 0x62);
      g_sysMon->printf("Changing exhaustBlowerTwo address from 0x60 to 0x62 \r");
      addressChangeCount++;
    }
    if(testDriver.deviceAtAddress(0x61)){
      testDriver.changeI2cAddress(0x61, 0x62);
      g_sysMon->printf("Changing exhaustBlowerTwo address from 0x61 to 0x62 \r");
      addressChangeCount++;
    }
  }
  if(addressChangeCount != 0){
    while(1){
      g_sysMon->printf("Bldc configuration error: Power cycle board to complete Bldc Controller Address rewrite\r");
      HAL_Delay(1000);
    }
  }

  // delete coolerBldc;
}

void Kiosk::powerIsOff_ISR() {
  // when main power goes down, the supply switches to UPS power.  In this mode
  //   there can be electrical sneak paths -- byways through which current can
  //   flow to places where it is not meant to.  We need to shut the sneak paths
  //   down by reconfiguring various processor pins.  This is a one time
  //   irreversible operation that renders the modules that use those pins
  //   inoperable.  Once this 'power is off' state has been entered the host PC
  //   is expected to order the device to shut down.  If it instead attempts to
  //   continue operating the kiosk, it will likely encounter numerous
  //   errors due to the pin reconfiguration performed in this function.
  //_servo[Servo::CUTTER]->eliminateElectricalSneakPaths();DMD
}

//
// private
//

void Kiosk::executeCommand(Cmd cmd, Response& response) {
  char holdStr[40];

  // initialize response
  response.clear();
  response.setErrorCode(cmd.errorCode());
  response.setInvalidParamNum(cmd.invalidParamNum());

  // if there are any errors, do not continue
  if (cmd.errorCode() != Cmd::OK) {
    return;
  }

  // has controller been enabled?
  bool thisIsTheEnableCommand = (cmd.moduleName() == Cmd::MISC) &&
                                (cmd.cmdName() == Cmd::ENABLE_CONTROLLER);
  if (!_enabled && !thisIsTheEnableCommand) {
    response.setErrorCode(Cmd::CONTROLLER_DISABLED);
    return;
  }

  _commandToProcessCount++;

  // working variables
  int unitNum = cmd.unitNum();
  Cmd::CmdName cmdName = cmd.cmdName();
  const InterruptLog::Record* interruptLogRecord;
  int recordNum;
#if SERVOHISTORY
  bool captureStartOfMove;
  int freqDivisor;
#endif
  int kp = 0, kd= 0 , ki = 0;

  // execute command
  Cmd::Error err = Cmd::OK;
  // g_sysMon->printf("%s %d %s \r\n",Cmd::_moduleNameStr[static_cast<int>(cmd.moduleName())], unitNum, Cmd::_commandNameStr[static_cast<int>(cmdName)]);
  switch (cmd.moduleName()) {
    // switch commands
    case Cmd::SWITCH:
      switch (cmdName) {
        case Cmd::GET_STATUS:
          response.addIntVal(0);
          break;
        case Cmd::ON:
          switch(unitNum){
            case BEAN_LOAD_UNIT:
              _beanLoad->execOK(BeanGate::OPEN);
              break;
            case BEAN_DROP_OPEN_UNIT:
              if( _beanSlideStepperGate ){
                _beanSlideStepperGate->execOK(StepperGate::OPEN);
              }
              break;
            case BEAN_DROP_CLOSE_UNIT:
              _beanDrop->execOK(BeanGate::CLOSE);
              break;
            case DRUM_AGITATOR_REV_UNIT:
              _drumAgitator->setState( Motor::Forward );
              g_sysMon->printf("Drum ag Forward command received\r");
              break;
            case MAIN_BLOWER_REV_UNIT:
              if (Constants::mainBlowerAllowReverse(Config::id())) {   // lab test condition only
                _mainBlower->setState( Motor::Reverse, true );
                g_sysMon->printf("BLOWER: on=REVERSE-RAW\r");
              }
              break;
            case DRUM_AGITATOR_RESET:
              _drumAgitatorDriver->chip_reset();
              g_sysMon->printf("Drum ag RESET command received\r");
              break;
            case MAIN_BLOWER_RESET:
              if (_mainBlowerBldcDriver){
                _mainBlowerBldcDriver->chip_wake(); 
                _mainBlowerBldcDriver->resumeComms();
                g_sysMon->printf("main blower wake chip command received\r");
              }
              break;
            case EXHAUST_BLOWER_RESET:
              if (_coolerBldc){
                _coolerBldc->chip_wake(); 
                _coolerBldc->resumeComms();
                g_sysMon->printf("exhaust blower wake chip command received\r");
              }
              break;
            case EXHAUST_BLOWER_TWO_RESET:
              if (_coolerBldcTwo){
                _coolerBldcTwo->chip_wake(); 
                _coolerBldcTwo->resumeComms();
                g_sysMon->printf("exhaust blower 2 wake chip command received\r");
              }
              break;
            case BLU_COOLING_TRAY_RESET:
              if (_bluCoolingTrayMotorDriver){
                _bluCoolingTrayMotorDriver->chip_wake(); 
                g_sysMon->printf("cooling tray stepper wake chip command received\r");
              }
              break;
            case V24_MOTOR_UNIT:
              _bypass->v24Power( true );
              break;
            case COOLER_FAN1_UNIT:
              _systemCoolingFan1->enable();
              break;
            case COOLER_FAN2_UNIT:
              _systemCoolingFan2->enable();
              break;
            case COOLER_FAN3_UNIT:
              _systemCoolingFan3->enable();
              break;
            case COOLER_FAN4_UNIT:
              _systemCoolingFan4->enable();
              break;
            default:
              break;
          }
          break;
        case Cmd::OFF:
          switch(unitNum){
            case BEAN_LOAD_UNIT:
              _beanLoad->execOK(BeanGate::CLOSE);
              break;
            case BEAN_DROP_OPEN_UNIT:
              _beanDrop->execOK(BeanGate::CLOSE);
              break;
            case BEAN_DROP_CLOSE_UNIT:
              _beanDrop->execOK(BeanGate::OPEN);
              break;
            case DRUM_AGITATOR_REV_UNIT:
              _drumAgitator->setState( Motor::Off );
              g_sysMon->printf("Drum ag Off command received\r");
              break;
            case MAIN_BLOWER_REV_UNIT:
              if (Constants::mainBlowerAllowReverse(Config::id())) {   // lab test condition only
                _mainBlower->setState(Motor::Forward, true );
                g_sysMon->printf("BLOWER: off=FORWARD-RAW\r");
              }
              break;
            case MAIN_BLOWER_RESET:
              if (_mainBlowerBldcDriver){
                _mainBlowerBldcDriver->chip_sleep(); 
                g_sysMon->printf("main blower sleep chip command received\r");
              }
              break;
            case EXHAUST_BLOWER_RESET:
              if (_coolerBldc){
                _coolerBldc->chip_sleep(); 
                g_sysMon->printf("exhaust blower sleep chip command received\r");
              }
              break;
            case EXHAUST_BLOWER_TWO_RESET:
              if (_coolerBldcTwo){
                _coolerBldcTwo->chip_sleep(); 
                g_sysMon->printf("exhaust blower 2 sleep chip command received\r");
              }
              break;
            case BLU_COOLING_TRAY_RESET:
              if (_bluCoolingTrayMotorDriver){
                _bluCoolingTrayMotorDriver->chip_sleep(); 
                g_sysMon->printf("cooling tray stepper sleep chip command received\r");
              }
              break;
            case V24_MOTOR_UNIT:
              _bypass->v24Power( false );
              break;
            case COOLER_FAN1_UNIT:
              _systemCoolingFan1->disable();
              break;
            case COOLER_FAN2_UNIT:
              _systemCoolingFan2->disable();
              break;
            case COOLER_FAN3_UNIT:  
              _systemCoolingFan3->disable();
              break;
            case COOLER_FAN4_UNIT:  
              _systemCoolingFan4->disable();
              break;
            case BLDC_ADDRESSES_RESET:
              if (_mainBlowerBldcDriver){
                _mainBlowerBldcDriver->changeI2cAddress( 0x61, 0x60); 
                g_sysMon->printf("main blower address reset from 0x61 to 0x60\r");
              }
              if (_coolerBldcTwo){
                _coolerBldcTwo->changeI2cAddress( 0x62, 0x60); 
                g_sysMon->printf("exhaust blower 2 address reset from 0x62 to 0x60\r");
              }
              _resetProcessor = true;
              g_sysMon->printf("RESET_CONTROLLER command received\r");

              break;
            default:
              break;
          }
          break;

        case Cmd::CONFIGURE_STEPPERGATE:
          switch(static_cast<BeanSlideStepperGateUnit>(unitNum))
          {
            case BeanSlideStepperGateUnit::SetCurrentLimit:
            {
              /* set current limit target */
              if(_beanSlideStepperGate != nullptr)
              {
                _beanSlideStepperGate->setCurrentLimit(float(cmd.param(0)->intValue()));
              }
              break;
            }
            case BeanSlideStepperGateUnit::SetOpenTravelDistance:
            {
              /* set travel distance target */
              if(_beanSlideStepperGate != nullptr)
              {
                _beanSlideStepperGate->setOpenTravelDistance(long(cmd.param(0)->intValue()));
              }
              break;
            }
            case BeanSlideStepperGateUnit::SetCloseTravelDistance:
            {
              /* set travel distance target */
              if(_beanSlideStepperGate != nullptr)
              {
                _beanSlideStepperGate->setCloseTravelDistance(long(cmd.param(0)->intValue()));
              }
              break;
            }
            case BeanSlideStepperGateUnit::GetOpenTravelDistance:
            {
              if(_beanSlideStepperGate != nullptr)
              {
                /*  get travel distance target */
                long travelDistance = _beanSlideStepperGate->getOpenTravelDistance();
                response.addIntVal(travelDistance);
              }
              else
              {
                response.addIntVal(-1);
              }

              break;
            }
            case BeanSlideStepperGateUnit::GetCloseTravelDistance:
            {
              if(_beanSlideStepperGate != nullptr)
              {
                /*  get travel distance target */
                long travelDistance = _beanSlideStepperGate->getCloseTravelDistance();
                response.addIntVal(travelDistance);
              }
              else
              {
                response.addIntVal(-1);
              }
              break;
            }
            case BeanSlideStepperGateUnit::SetSpeed:
            {
              if( _beanSlideStepperGate != nullptr)
              {
                /* set speeds */
                _beanSlideStepperGate->setSpeed(float(cmd.param(0)->intValue()));
                _beanSlideStepperGate->setOpenSpeed(float(cmd.param(0)->intValue()));
                _beanSlideStepperGate->setCloseSpeed(float(cmd.param(0)->intValue()));
              }
              break;
            }
            case BeanSlideStepperGateUnit::SetAccel:
            {
              if( _beanSlideStepperGate != nullptr )
              {
                /* set accel and decel  */
                _beanSlideStepperGate->setAccelTarget(float(cmd.param(0)->intValue()));
              }
              break;
            }
            default:
              break;
          }
          break;

        case Cmd::OFFA:
          break;
        case Cmd::ONA:
          break;
        default:
          err = Cmd::INVALID_CMD_NAME;
          break;
      }
      break;

    // pwm commands
    case Cmd::VOUT:
      switch (cmdName) {
        case Cmd::PWM:
          switch(unitNum){
            case HwPwm::COOLER_BLOWER_ALT:
              if( _coolerBlowerTwo ){
                _coolerBlowerTwo->setSpeed(cmd.param(0)->intValue());
              }
              break;
            case HwPwm::COOLER_BLOWER:
              _coolerBlower->setSpeed(cmd.param(0)->intValue());
              break;
            case HwPwm::DRUM_AGITATOR:
              _drumAgitator->setSpeed( cmd.param(0)->intValue());
              break;
            case HwPwm::BYPASS_MOTOR:
              //_hwPwm[HwPwm::BYPASS_MOTOR]->setDutyCycle( cmd.param(0)->intValue() );
              if(_bypass){
                _bypass->goToPosition( cmd.param(0)->intValue() );
              }
              break;
            case HwPwm::BYPASS_STEPPER:
              if(_bypassStepper){
                _bypassStepper->writeReg32( 
                    TicStepper::SetTargetPosition,
                    int32_t(cmd.param(0)->intValue() * _bypassStepper->microStepsPerStep())
                    );
              }
              break;
            default:
              break;
          }
          break;
        case Cmd::DIRECTION:
          switch(unitNum){
            case HwPwm::DRUM_AGITATOR:
              if(_drumAgitator){
                _drumAgitator->setState( 0 == cmd.param(0)->intValue() ? Motor::Forward : Motor::Reverse );
              }
              break;
            default:
              break;
          }
          break;
        default:
          err = Cmd::INVALID_CMD_NAME;
      }
      break;

    // vfd commands
    case Cmd::VFD:
      switch (cmdName) {
        case Cmd::ON:
          _mainBlower->setState( Motor::On, true);
          break;
        case Cmd::OFF:
          _mainBlower->setState( Motor::Off, true );
          break;
        case Cmd::PWM:
          _mainBlower->setSpeed( cmd.param(0)->intValue(), true);
          char buf[50];
          snprintf(buf, sizeof(buf), "\rVFD:Blower speed = %d\r", cmd.param(0)->intValue());
          g_sysMon->printf( buf );
          break;
        case Cmd::GET_HISTORY_SIZE:
//          response.addIntVal(Blower::MaxRecords);
          break;
        case Cmd::GET_ROAST_PROFILE:
          recordNum = cmd.param(0)->intValue();
//          response.addIntVal(_blower->profileTime(recordNum));
//          response.addIntVal(_blower->profileFreq(recordNum));
          break;
        case Cmd::SET_ROAST_PROFILE:
          recordNum = cmd.param(0)->intValue();
//          _blower->profileTime(recordNum, cmd.param(1)->intValue());
//          _blower->profileFreq(recordNum, cmd.param(2)->intValue());
          break;
        default:
          err = Cmd::INVALID_CMD_NAME;
      }
      break;

    // opto commands
    case Cmd::OPTO:
      switch (cmdName) {
        case Cmd::GET_ALL_VALUES:
          {
            // return all limit switch values
            snprintf(holdStr,sizeof(holdStr),"Tp:%d,Bp:%d,Cp:%d,Cc:%d", \
                     int(_trayIsPresent ? _trayIsPresent->state() : -1),      \
                     int(_bucketIsPresent ? _bucketIsPresent->state() : -1),    \
                     int(_chaffCanIsPresent ? _chaffCanIsPresent->state() : -1),  \
                     _bluCoolingTrayStepperGate ? _bluCoolingTrayStepperGate->getSensorStatus() : 0);

            response.addStrVal(holdStr,strlen(holdStr));
          }
          break;
        default:
          err = Cmd::INVALID_CMD_NAME;
      }
      break;

    // comm commands
    case Cmd::COMM:
      switch (cmdName) {
        case Cmd::GET_ALL_VALUES:
          {
            char commStr[20] = "";
            response.setStrVal(commStr);
          }
          break;
        default:
          err = Cmd::INVALID_CMD_NAME;
      }
      break;

    // temperature sensor commands
    case Cmd::TEMP_SENSOR:
      switch (cmdName)
      {
        case Cmd::GET_VALUE:
          uint32_t temp;
          response.addIntVal((int)_tempSensor[unitNum]->getValueX2(temp));
          response.addIntVal(temp);
          break;

        case Cmd::GET_THERMOCOUPLE_OFFSET_F:
        {
          int32_t offset {0};
          _nvStore->read( NvStore::NvReg(NvStore::Int_tcOffsetFbase + unitNum), offset );
          response.addIntVal(offset);
          g_sysMon->printf("%s offset read: %dF\r", _tempSensor[unitNum]->tcString(), offset );
        }
        break;

        case Cmd::SET_THERMOCOUPLE_OFFSET_F:
        {
          int32_t offset = cmd.param(0)->intValue();
          g_sysMon->printf("Set %s offset command received: %dF ", _tempSensor[unitNum]->tcString(), offset );
          if( NvError::Success == _nvStore->write( NvStore::NvReg(NvStore::Int_tcOffsetFbase + unitNum), offset, true )){
            g_sysMon->printf("success\r");
          }else{
            err = Cmd::FLASH_WRITE_FAILURE;
            g_sysMon->printf("flash write failure\r");
          }
        }
        break;

        default:
          err = Cmd::INVALID_CMD_NAME;
      }
      break;

    // analog sensor commands
    case Cmd::ANALOG_SENSOR:
      switch (cmdName)
      {
        case Cmd::GET_VALUE:
          if( int(AnalogChannels::Num) > unitNum )
          {
            if( nullptr != _analogChannels[unitNum] )
            {
              int val {5555};
              HAL_StatusTypeDef status;
              if( (status = _analogChannels[unitNum]->readImmediate( val )) == HAL_OK )
              {
                char voltageStr[20];
                snprintf(voltageStr, sizeof(voltageStr), "%0.0fmV", (1000 * _acVoltage->getVoltage(val))); // Convert milli voltage to string
                response.addStrVal(voltageStr, strlen(voltageStr)); // Add string value to response
              }
              else
              {
                g_sysMon->printf("%s: HAL_status = %d\r", _analogChannels[unitNum]->name(), status );
                err = Cmd::OPERATION_FAILED;
              }
            }else
            {
              err = Cmd::OPERATION_FAILED;
            }
          }
          else
          {
            err = Cmd::INVALID_UNIT_NUM;
          }
          break;
      default:
          err = Cmd::INVALID_CMD_NAME;
          break;
      }
      break;
    // misc commands
    case Cmd::MISC:
    {
      switch (cmdName) 
      {
        case Cmd::ENABLE_CONTROLLER:
          _enabled = true;
          break;
        case Cmd::RESET_CONTROLLER:
          _resetProcessor = true;
          g_sysMon->printf("RESET_CONTROLLER command received\r");
          break;
        case Cmd::OFF:
          _systemShutdownDelay_sec = cmd.param(0)->intValue();
          _shutDownSystem = true;
          {
            char outStr[100];
            snprintf( outStr, sizeof(outStr), "_systemShutdownDelay <- %0ds\r_shutDownSystem <- true\r", _systemShutdownDelay_sec);
            g_sysMon->printf(outStr);
          }
          break;
        case Cmd::GET_HISTORY_SIZE:
          response.addIntVal(g_interruptLog->size());
          break;
        case Cmd::GET_HISTORY_RECORD:
          recordNum = cmd.param(0)->intValue();
          interruptLogRecord = g_interruptLog->getRecord(recordNum);
          response.addIntVal(interruptLogRecord->time_us);
          response.addIntVal(interruptLogRecord->interrupt);
          response.addIntVal(interruptLogRecord->event);
          break;
        case Cmd::TEST_WRITE:
          _testValue = cmd.param(0)->intValue();
          break;
        case Cmd::TEST_READ:
          response.addIntVal(_testValue);
          break;
        case Cmd::GET_FIRMWARE_VERSION:
          response.setStrVal(Version::versionStr(), strlen(Version::versionStr()));
          break;
        case Cmd::GET_FIRMWARE_GIT_HASH:
          response.setStrVal(Version::gitHashStr(), strlen(Version::gitHashStr()));
          snprintf(holdStr,sizeof(holdStr),"%d", Constants::roasterProtocolVersion(Config::id()));
          response.addStrVal(holdStr,strlen(holdStr));
          snprintf(holdStr,sizeof(holdStr),"%d", Constants::roasterAPIversion(Config::id()) );
          response.addStrVal(holdStr,strlen(holdStr));
          break;
        case Cmd::GET_RS232_ERROR_COUNTS:
          int parityErrCt, noiseErrCt, frameErrCt, overrunErrCt, unknownErrCt;
          _hostSerialPort->getErrorCounts(parityErrCt, noiseErrCt, frameErrCt,
                                          overrunErrCt, unknownErrCt);
          response.addIntVal(parityErrCt);
          response.addIntVal(noiseErrCt);
          response.addIntVal(frameErrCt);
          response.addIntVal(overrunErrCt);
          response.addIntVal(unknownErrCt);
          break;
        case Cmd::RESET_RS232_ERROR_COUNTS:
          _hostSerialPort->resetErrorCounts();
          break;
        case Cmd::TEST:
          {
            g_sysMon->printf("getState: %d\r", getState() );
            g_sysMon->printf("ExhaustBlowerCrit: getEventMask: %04X, %s\r", g_sysMon->getEventMask(EventID::ExhaustBlowerCrit), g_sysMon->gateEvent(EventID::ExhaustBlowerCrit) ? " gated":" not gated" );
            g_sysMon->printf("ExhaustBlowerOneRuntime: getEventMask: %04X, %s\r", g_sysMon->getEventMask(EventID::ExhaustBlowerOneRuntime), g_sysMon->gateEvent(EventID::ExhaustBlowerOneRuntime) ? " gated":" not gated" );
            g_sysMon->printf("ExhaustBlowerTwoRuntime: getEventMask: %04X, %s\r", g_sysMon->getEventMask(EventID::ExhaustBlowerTwoRuntime), g_sysMon->gateEvent(EventID::ExhaustBlowerTwoRuntime) ? " gated":" not gated" );
            g_sysMon->printf("RoastFailedToReachTarget: getEventMask: %04X, %s\r", g_sysMon->getEventMask(EventID::RoastFailedToReachTarget), g_sysMon->gateEvent(EventID::RoastFailedToReachTarget) ? " gated":" not gated" );
            break;
          }
        case Cmd::GET_TEST_MODE:
          response.addIntVal(_testMode);
          break;
        case Cmd::SET_TEST_MODE:
          {
            _testMode = cmd.param(0)->intValue();
            this->testModeChange();
          }
          break;
        case Cmd::SET_INDIVIDUAL_TEST_MODE:
          {
            cmd.param(1)->intValue() ? \
                _testMode |= cmd.param(0)->intValue() : \
                _testMode &= ~cmd.param(0)->intValue() ;

            this->testModeChange();
          }
          break;
        case Cmd::GET_SERIAL_NUMBER:
          response.setStrVal(Config::serialNumber());
          break;
        case Cmd::SET_SERIAL_NUMBER:
          if( _config->writeFlash( Config::SERIES(cmd.param(0)->intValue()), cmd.param(1)->intValue() ) ) {
            _config->updateFromFlash();
          }else{
            err = Cmd::FLASH_WRITE_FAILURE;
          }
          break;
        case Cmd::GET_ROASTER_NAME:
          response.setStrVal(Config::modelStr());
          break;
        case Cmd::GET_API_VERSION:
          response.addIntVal( Constants::roasterAPIversion(Config::id()) );
          break;
        case Cmd::SET_LOG_LEVEL:
          {
            int p0 = cmd.param(0)->intValue();
            if( _logLevel < NUM_LOG_LEVELS ){
              _logLevel = LogLevel( p0 );
            }else{
              err = Cmd::INVALID_PARAM;
            }
          }
          break;
        case Cmd::GET_LOG_LEVEL:
          response.addIntVal( _logLevel );
          break;
        case Cmd::SET_ALTITUDE_FEET:
          {
            int32_t altitude = cmd.param(0)->intValue();
            g_sysMon->printf("Set altitude command received: %d\' ", altitude );
            if( NvError::Success == _nvStore->write( NvStore::Int_altitudeFeet, altitude, true )){
              g_sysMon->printf("success\r");
              updateMaxVFDfreq();
            }else{
              err = Cmd::FLASH_WRITE_FAILURE;
              g_sysMon->printf("flash write failure\r");
            }
          }
          break;
        case Cmd::GET_ALTITUDE_FEET:
          {
            int32_t altitude;
            // only possible error is invalid reg, but compiler would catch that here
            _nvStore->read( NvStore::Int_altitudeFeet, altitude );
            response.addIntVal(altitude);
          }
          break;

        case Cmd::  GET_TC_STATS:
          {
            bool clearCount = bool( cmd.param(0)->intValue() );
            //RFW-521
            logTCretries();
          }
          break;

        case Cmd::GET_TC_MAX_ERRORS:
          {
            int32_t maxErrs {0};
            _nvStore->read( NvStore::Int_tcConsecutiveErrors, maxErrs );
            response.addIntVal(maxErrs);
          }
          break;

        case Cmd::SET_TC_MAX_ERRORS:
          {
            int32_t maxErrs = cmd.param(0)->intValue();
            g_sysMon->printf("Set TC maxium consecutive errors command received: %d ", maxErrs );
            if( NvError::Success == _nvStore->write( NvStore::Int_tcConsecutiveErrors, maxErrs, true )){
              g_sysMon->printf("success\r");
            }else{
              err = Cmd::FLASH_WRITE_FAILURE;
              g_sysMon->printf("flash write failure\r");
            }
          }
          break;

        case Cmd::GET_COOLER_BLOWER_FAST:
          response.addIntVal( _coolerBlower->getFastPwm() );
          break;

        case Cmd::SET_COOLER_BLOWER_FAST:
          {
            int32_t fastCoolerBlowerSpeed {cmd.param(0)->intValue()};
            NvError err = _nvStore->write( NvStore::Int_FastCoolerBlowerSpeed, fastCoolerBlowerSpeed, true );
            if( err != NvError::Success){
              g_sysMon->printf( "failed to write coolerblowerfast to nvStore: %d \r", int(err) );
            }
            fastCoolerBlowerSpeed = _coolerBlower->getFastPwm();
            g_sysMon->printf( "Fast Cooler Blower speed set to %d\r", fastCoolerBlowerSpeed );
          }
          break;

        case Cmd::GET_FLOW_REVERSAL_COMPENSATION:
          {
            int value =  _coolerBlower->getFlowReversalCompPwm(); 
            response.addIntVal(value);
            value == 0 ? g_sysMon->printf( "Inlet Flow Reversal Compensation disabled\r" ) : g_sysMon->printf( "Inlet Flow Reversal Compensation Cooler Blower speed set to %d\r", value );
          }
          break;
        
        case Cmd::SET_FLOW_REVERSAL_COMPENSATION:
          {
            int32_t midCoolerBlowerSpeed {cmd.param(0)->intValue()};
            if( _nvStore->write( NvStore::Int_FlowReversalCompCoolerBlowerSpeed, midCoolerBlowerSpeed, true) != NvError::Success){
              g_sysMon->printf( "failed to write flowreversalcompensation to nvStore\r" );
            }
            midCoolerBlowerSpeed = _coolerBlower->getFlowReversalCompPwm();
            if (midCoolerBlowerSpeed == 0){
              g_sysMon->printf( "Set to 0, Inlet Flow Reversal Compensation disabled\r" );
            }
            else {
              g_sysMon->printf( "Inlet Flow Reversal Compensation Cooler Blower speed set to %d\r", midCoolerBlowerSpeed );
            }
            
          }
          break;

        case Cmd::GET_COOLING_TIME_SECONDS:
          {
            int32_t coolTimeS;
            if (_nvStore->read( NvStore::Int_fixedTimeCoolingSeconds, coolTimeS ) == NvError::Success){
              response.addIntVal(coolTimeS);
            }
            else{
              g_sysMon->printf( "failed to read user defined cooling time from nvStore\r" );
            }
          }
          break;

        case Cmd::SET_COOLING_TIME_SECONDS:
          {
            int32_t coolTime {cmd.param(0)->intValue()};
            if( _nvStore->write( NvStore::Int_fixedTimeCoolingSeconds, coolTime, true) != NvError::Success){
              g_sysMon->printf( "failed to write cooling time to nvStore\r" );
            }
            else {
              if(coolTime == 0){
                g_sysMon->printf( "Cooling time reset to default\r", coolTime);
              }
              else{
                g_sysMon->printf( "Cooling time set to %d seconds\r", coolTime);
              }
            }
            
          }
          break;

        case Cmd::GET_COOLING_AMBIENT_OFFSET:
          {
            int32_t ambientOffset;
            if (_nvStore->read( NvStore::Int_CoolerBlowerAmbientTempOffsetF, ambientOffset ) == NvError::Success){
              response.addIntVal(ambientOffset);
            }
            else{
              g_sysMon->printf( "failed to read user defined cooling ambient offset temperature target from nvStore\r" );
            }
          }
          break;

        case Cmd::SET_COOLING_AMBIENT_OFFSET:
          {
            int32_t ambientOffset {cmd.param(0)->intValue()};
            if( _nvStore->write( NvStore::Int_CoolerBlowerAmbientTempOffsetF, ambientOffset, true) != NvError::Success){
              g_sysMon->printf( "failed to write cooling ambient offset target to nvStore\r" );
            }
            else {
              if(ambientOffset == 0){
                g_sysMon->printf( "Cooling offset target reset to default\r", ambientOffset);
              }
              else{
                g_sysMon->printf( "Cooling offset target set to %d F\r", ambientOffset);
              }
            }
            
          }
          break;

        case Cmd::GET_COOLING_FIXED_TARGET:
          {
            int32_t fixedTarget;
            if (_nvStore->read( NvStore::Int_CoolerBlowerFixedTempTargetF, fixedTarget ) == NvError::Success){
              response.addIntVal(fixedTarget);
            }
            else{
              g_sysMon->printf( "failed to read user defined cooling ambient offset temperature target from nvStore\r" );
            }
          }
          break;

        case Cmd::SET_COOLING_FIXED_TARGET:
          {
            int32_t fixedTarget {cmd.param(0)->intValue()};
            if( _nvStore->write( NvStore::Int_CoolerBlowerFixedTempTargetF, fixedTarget, true) != NvError::Success){
              g_sysMon->printf( "failed to write cooling fixedf temp target to nvStore\r" );
            }
            else {
              if(fixedTarget == 0){
                g_sysMon->printf( "Cooling fixed target reset to default\r", fixedTarget);
              }
              else{
                g_sysMon->printf( "Cooling fixed target set to %d F\r", fixedTarget);
              }
            }
            
          }
          break;
        case Cmd::GET_COOL_DURATION_S:
          {
            // this is an old api function meant to return the amount of time it took for temperature read based cooling to occur
            int32_t coolDurationS;
            _nvStore->read( NvStore::Int_coolDurationS, coolDurationS );
            response.addIntVal(coolDurationS);
          }
          break;

        case Cmd::GET_RESET_CAUSE:
          {
            int strlen = snprintf(holdStr, sizeof(holdStr), "0x%08lx", _rccCsrCache);
            response.addStrVal(holdStr,strlen);
          };
          break;

        case Cmd::INTERNAL_WATCHDOG_EVENT:
          {
            response.addIntVal( _internalWatchdogEvent );
          }
          break;

        case Cmd::DISABLE_IWDG_SERVICE:
          {
            _disable_IWDG = Cmd::DISABLE_IWDG_SERVICE == cmdName ? true : false;
            g_sysMon->printf("IWDG turned %s\r", _disable_IWDG ? "OFF" : "On" );
          }
          break;

        case Cmd::ENABLE_MAIN_BLOWER_LOGS:
        {
          if (_mainBlowerBldcDriver){
            _mainBlowerBldcDriver->logRegistersOverride(true);
          }
          break;
        }
        
        case Cmd::DISABLE_MAIN_BLOWER_LOGS:
        {
          if (_mainBlowerBldcDriver){
            _mainBlowerBldcDriver->logRegistersOverride(false);
          }
          break;
        }
        default:
          err = Cmd::INVALID_CMD_NAME;
      }
      break;
    }
    //Motor commands
    //PS: Unit number is checked in Cmd::validate() !!!!
    case Cmd::MOTOR:
      switch (cmdName) {
        case Cmd::GET_MOTOR_INFO:
          {
            int   hz;
            switch (Cmd::Motors(unitNum)){
              case Cmd::Motors::MAIN_BLOWER:
                err = Cmd::COMMAND_DISABLED;
                if ( _mainBlowerBldcDriver ){
                  hz = _mainBlowerBldcDriver->getMeasuredSpeed();
                  err = Cmd::OK;
                  response.addIntVal(hz);
                }
                break;
              case Cmd::Motors::EXHAUST_BLOWER_ONE:
                err = Cmd::COMMAND_DISABLED;
                if ( _coolerBldc ){
                  hz = _coolerBldc->getMeasuredSpeed();
                  err = Cmd::OK;
                  response.addIntVal(hz);
                }
                break;
              case Cmd::Motors::EXHAUST_BLOWER_TWO:
                err = Cmd::COMMAND_DISABLED;
                if ( _coolerBldcTwo ){
                  hz = _coolerBldcTwo->getMeasuredSpeed();
                  err = Cmd::OK;
                  response.addIntVal(hz);
                }
                break;
              default:
                err = Cmd::INVALID_UNIT_NUM;
                break;
            }

            // _mbSerial->getRPM( ModbusVFD::DevSelect(unitNum), rpm );
            // _mbSerial->getCurrent( ModbusVFD::DevSelect(unitNum), current );
            // _mbSerial->getHertz( ModbusVFD::DevSelect(unitNum), hz );

            // response.addIntVal((int)(current * 10));
            // response.addIntVal((int)(rpm * 10));
          }
          break;

        case Cmd::DRUM_AGITATOR_INTERFACE:
        {
          /* convert unitNum to */
          Cmd::DrumAgitatorInterface interfaceID = Cmd::DrumAgitatorInterface(unitNum);
          if(_drumAgitator != nullptr)
          {
            switch(interfaceID)
            {
              case Cmd::DrumAgitatorInterface::SET_SPEED_FAST:
              {
                _drumAgitator->setState(Motor::State::Fast);
                break;
              }
              case Cmd::DrumAgitatorInterface::SET_SPEED_SLOW:
              {
                _drumAgitator->setState(Motor::State::Slow);
                break;
              }
              case Cmd::DrumAgitatorInterface::SET_SPEED_SLOWER:
              {
                _drumAgitator->setState(Motor::State::Slower);
                break;
              }
              case Cmd::DrumAgitatorInterface::SET_STALL_THRESHOLD:
              {
                int stallThreshold {cmd.param(0)->intValue()};
                static_cast<DrumAgitatorStepper*>(_drumAgitator)->setStallThreshold((uint8_t)stallThreshold);
                err = Cmd::OK;
                break;
              }
              case Cmd::DrumAgitatorInterface::GET_STALL_THRESHOLD:
              {
                int stallThreshold = static_cast<DrumAgitatorStepper*>(_drumAgitator)->getStallThreshold();
                response.addIntVal(stallThreshold);
                err = Cmd::OK;
                break;
              }
              case Cmd::DrumAgitatorInterface::SET_CURRENT_PERCENT:
              {
                int percent {cmd.param(0)->intValue()};
                Motor::Status status = static_cast<DrumAgitatorStepper*>(_drumAgitator)->setCurrentPercent(static_cast<float>(percent));
                err = (status == Motor::Status::Success) ? Cmd::OK : Cmd::OPERATION_FAILED;
                break;
              }
              case Cmd::DrumAgitatorInterface::GET_CURRENT_PERCENT:
              {
                float percent = static_cast<DrumAgitatorStepper*>(_drumAgitator)->getCurrentPercent();
                response.addIntVal(static_cast<int>(percent));
                err = Cmd::OK;
                break;
              }
              default:
              {
                err = Cmd::INVALID_PARAM;
                break;
              }
            }
          }
          else
          {
            err = Cmd::OPERATION_FAILED;
          }
          break;
        }
        case Cmd::SET_DRUMAG_TORQUE:
        {
          if(_drumAgitatorDriver)
          {
            int percent10x {cmd.param(0)->intValue()};
            float percent = percent10x/10.0f;
            _drumAgitatorDriver->setCurrentPercent(percent);
            err = Cmd::OK;
          }
          break;
        }
        case Cmd::SET_DRUMAG_PARAMS:
          /*  Usage: mot 0 sdap maxPct stallThresh period microstep
              default: mot 0 sdap 50 0 8438 8
           */
          if(_drumAgitator && _drumAgitatorDriver)
          {
            uint16_t maxPct      = (uint16_t)cmd.param(0)->intValue();
            uint8_t  stallThresh = (uint8_t) cmd.param(1)->intValue();
            uint32_t period      = (uint32_t)cmd.param(2)->intValue();
            uint16_t microstep   = (uint16_t)cmd.param(3)->intValue();
            static_cast<DrumAgitatorStepper*>(_drumAgitator)->setMotorParams(maxPct, stallThresh, period, microstep);
            err = Cmd::OK;
          }
          break;

        case Cmd::SET_DRUMAG_PERIOD:
          if(_drumAgitator){
            uint32_t period = (uint32_t)cmd.param(0)->intValue();
            static_cast<DrumAgitatorStepper*>(_drumAgitator)->setTargetPeriod(period);
            err = Cmd::OK;
          }
          break;

        case Cmd::SET_REG:
        case Cmd::GET_REG:
          {
            if( unitNum < 0
                || unitNum >= int(Cmd::Motors::NUM_UNITS)
                || nullptr == _bldcMotorList[unitNum]
              )
            {
              err = Cmd::INVALID_UNIT_NUM;
              break;
            }

            MCT8329aRegAddr
                      regAddr {uint8_t(cmd.param(0)->intValue())};
            int32_t       msb     {cmd.param(1)->intValue()};
            int32_t       lsb     {cmd.param(2)->intValue()};


            uint32_t  mask    {uint32_t(((long(1) << (msb - lsb + 1)) - 1) << lsb)};

            uint32_t  regData {_bldcMotorList[unitNum]->getReg(regAddr)};

            g_sysMon->printf("MCT8329A REG mask 0x%08x, regData 0x%08x", mask, regData);

            uint32_t subReg {0};
            if(Cmd::SET_REG == cmdName)
            {
               // SET_REG
              subReg = cmd.param(3)->intValue();
              regData &= ~mask;
              regData |= ((subReg << lsb) & mask);
              _bldcMotorList[unitNum]->setReg( regAddr, regData );

              g_sysMon->printf(", new regData 0x%08x\r", regData);
            }
            else
            {
              // GET_REG
              subReg = (mask & regData) >> lsb;
              response.addIntVal( subReg );

              g_sysMon->printf(", subReg 0x%x\r", subReg);
            }
            err = Cmd::OK;
          }

          break;

        case Cmd::SET_TEST_CHIP_FREEZE:
          {
            err = Cmd::COMMAND_DISABLED;

            #ifdef MCT8329_TEST_MODE_ENABLED

            /*
                usage: sudo sbc -l mot 0 stcf 40
            */

            if( unitNum < 0
                || unitNum >= int(Cmd::Motors::NUM_UNITS)
                || nullptr == _bldcMotorList[unitNum]
              )
            {
              err = Cmd::INVALID_UNIT_NUM;
            }
            else
            {
              uint32_t freezeCount = static_cast<uint32_t>(cmd.param(0)->intValue());
              _bldcMotorList[unitNum]->setTestChipFreeze(freezeCount);
              g_sysMon->printf("SET_TEST_CHIP_FREEZE: unit %d freezeCount %u\r", unitNum, freezeCount);
              err = Cmd::OK;
            }
            #endif


            
            break;
          }


        case Cmd::TOGGLE_MAIN_BLOWER_LOGS:
        {
          /*  usage: MOT 0 TML */
            /* responds true if main blower logs have been enabled, false if disabled */
            MainBlower *mb = static_cast<MainBlower *>(_mainBlower);
            if (mb)
            {
                response.addIntVal(mb->toggleLogging());
            }
            else
            {
                err = Cmd::COMMAND_DISABLED;
            }
            break;
        }

        case Cmd::TOGGLE_MB_MCT8329A_LOGS:
        {
          /*  usage: MOT 0 TMEL */
            /* responds true if motor extra logs have been enabled, false if disabled */
            if (_mainBlowerBldcDriver != nullptr)
            {
                response.addIntVal(_mainBlowerBldcDriver->toggleExtraLogs());
            }
            else
            {
                err = Cmd::COMMAND_DISABLED;
            }
            break;
        }

        case Cmd::GET_MOTOR_MIN_DUTY_CYCLE:
        case Cmd::SET_MOTOR_MIN_DUTY_CYCLE:
        case Cmd::GET_MOTOR_MAX_DUTY_CYCLE:
        case Cmd::SET_MOTOR_MAX_DUTY_CYCLE:
          {
            if( unitNum < 0
                || unitNum >= int(Cmd::Motors::NUM_UNITS)
                || nullptr == _bldcMotorList[unitNum]
              )
            {
              err = Cmd::INVALID_UNIT_NUM;
              break;
            }
            MCT8329a_BldcDriver * motor = _bldcMotorList[unitNum];
            if( cmdName == Cmd::GET_MOTOR_MIN_DUTY_CYCLE )
            {
              response.addIntVal( motor->getMinSpeedPct10x() );
              err = Cmd::OK;
            }
            else if( cmdName == Cmd::SET_MOTOR_MIN_DUTY_CYCLE )
            {
              motor->setMinSpeedPct10x( (uint32_t)cmd.param(0)->intValue() );
              err = Cmd::OK;
            }
            else if( cmdName == Cmd::GET_MOTOR_MAX_DUTY_CYCLE )
            {
              response.addIntVal( motor->getMaxSpeedPct10x() );
              err = Cmd::OK;
            }
            else // SET_MOTOR_MAX_DUTY_CYCLE
            {
              motor->setMaxSpeedPct10x( (uint32_t)cmd.param(0)->intValue() );
              err = Cmd::OK;
            }
            break;
          }
        
        default:
          err = Cmd::INVALID_CMD_NAME;
          break;
      };

      break;

      // SYS commands
      case Cmd::SYS:
      {
        switch (cmdName)
        {
          case Cmd::SEND_LOG_MESSAGE:
            g_sysMon->printf("External Message Received:  %s\r",cmd.param(0)->string());
            err = Cmd::OK;
            break;
          case Cmd::READ_NVSTORE_REG:
            {
              int32_t value = 0;
              if (_nvStore->read(NvStore::NvReg(cmd.param(0)->intValue()), value) != NvError::Success){
                err = Cmd::OPERATION_FAILED;
              } 
              else{
                response.addIntVal(value);
              }
            }
            break;
          case Cmd::GET_ALL_VALUES:
            {
              // char buffer[96];
              // snprintf(buffer, sizeof(buffer) , "\"state\":\"%d\",\"readyToRoast\":\"%d\",\"hopperPresent\":\"%d\",\"beansInHopper\":\"%d\"",\
              //          int(this->state()), 1, 1, _beanLoad->getHopperStatus());
              // response.setStrVal(buffer, strlen(buffer));
              
              response.addIntVal( this->state() );
              response.addIntVal( int(this->state() == Kiosk::ST_READY));
              response.addIntVal( _beanLoad->getHopperStatus() );
            }
            break;
          case Cmd::CLEAR_ALL_ALARM:
          {
            g_sysMon->clearAllEventsUnconditional();
            g_sysMon->printf("CLEAR_ALL_ALARMS\r");
          }
          break;

          case Cmd::CLEAR_FAILURE_ALARM:
          {
            int alarm = cmd.param(0)->intValue();
            EventID eventId = EventID(alarm);
            g_sysMon->clearEventUnconditional(eventId);
            g_sysMon->printf(
                "CLEAR_FAILURE_ALARM: %d %s\r",
                alarm,
                g_sysMon->getTagEventMsg( eventId )
              );
          }
          break;

          case Cmd::TEST_FAILURE_ALARM:
          {
            int alarm = cmd.param(0)->intValue();
            EventID eventId = EventID(alarm);
            g_sysMon->ignorePasses(eventId);
            g_sysMon->event( MsgType::TEST, eventId, SysMonResult::Fail, 101 );
            break;
          }

          case Cmd::SET_FAILURE_ALARM:
          {
            int alarm = cmd.param(0)->intValue();
            int type = cmd.param(1)->intValue();
            EventID eventId = EventID(alarm);
            MsgType msgType = MsgType(type);
            g_sysMon->ignorePasses(eventId);
            g_sysMon->event( msgType, eventId, SysMonResult::Fail, 101 );
            break;
          }

          case Cmd::GET_ALARM_CONDITIONS:
          {
            //if p0, 0 == report all, 1 == critical only
            EventSeverity severity  = (cmd.param(0)->intValue() == 0 ) ? EventSeverity::AllMask : EventSeverity::CriticalNotify;
            uint32_t eventArray[ int(EventID::NumEventIndex) ];

            g_sysMon->getAlarmConditions(eventArray, int(EventID::NumEventIndex), severity);

            for( int i=0; i< int(EventID::NumEventIndex); i++){
              response.addIntVal(eventArray[i]);
            }
          }
          break;

          case Cmd::GET_ALARM_DATA:
          {
            char holdStr[10];
            int alarm = cmd.param(0)->intValue();
            EventID eventId = EventID(alarm);
            bool alarmSet = g_sysMon->isEventFailDetected(EventID(alarm), EventSeverity::AllMask);
            const char *pVerboseStr =  alarmSet ? g_sysMon->getFailEventMsg(eventId)
                                          : g_sysMon->getPassEventMsg(eventId);

            const char *pTagStr = g_sysMon->getTagEventMsg(eventId);
            const char *level   = g_sysMon->getEventLevel(eventId);
            int   full_severity = g_sysMon->getEventSeverity(eventId);
            char severityStr[12];
            snprintf(severityStr, sizeof(severityStr), "0x%x", full_severity);
            
            if( nullptr == level ){
              err = Cmd::INVALID_PARAM;
              break;
            }
            snprintf(holdStr, sizeof(holdStr),"%d", alarmSet );
            response.setStrVal(holdStr, strlen(holdStr));
            response.addStrVal(pTagStr, strlen(pTagStr));
            response.addStrVal(pVerboseStr, strlen(pVerboseStr));
            response.addStrVal(level, strlen(level));
            response.addStrVal(severityStr, strlen(severityStr));

            g_sysMon->printf("GET_ALARM_DATA: set=%u Tag=%s Verb=%s Level=%s Severity=0x%x\r",alarmSet, pTagStr, pVerboseStr, level, full_severity );
          }
          break;

          case Cmd::RUN_BIST:
          {
            int test = cmd.param(0)->intValue();

            if ( _selfTest->Bist(Tests(cmd.param(0)->intValue())) == SelfTest::Failed ){
              g_sysMon->printf("BIST: Failed to start test=%d. Wrong state or not supported roaster.\r", Tests(cmd.param(0)->intValue()));
              err = Cmd::BIST_START_FAILED;
            }else{
              g_sysMon->printf("BIST: starting test=%u\r", test);
            }

          }
          break;

          case Cmd::GET_TEST_RESULT:
          {
            char holdStr[100];
            int test = cmd.param(0)->intValue();
            bool firstTime = true;
            SelfTest::Status status = SelfTest::Passed;

            for(int i=0; i < _selfTest->_testInfo[test].subtTestCount ; i++)
            {
              if ( _selfTest->_testInfo[test].subTest[i].status == SelfTest::Pending )
              {
                status = SelfTest::Pending;
                break;
              }
              if( _selfTest->_testInfo[test].subTest[i].status == SelfTest::Failed  )
              {
                status = SelfTest::Failed;
                if( firstTime )
                {
                  firstTime = false;
                  snprintf(holdStr, sizeof(holdStr),"%d", SelfTest::Failed );
                  response.setStrVal(holdStr, strlen(holdStr));
                  snprintf(holdStr, sizeof(holdStr),"%s", "Failed");
                  response.addStrVal(holdStr, strlen(holdStr));
                }
                EventID eventId = _selfTest->_testInfo[int(test)].subTest[i].eventId;
                const char *pTagStr = g_sysMon->getTagEventMsg(eventId);
                response.addStrVal(pTagStr, strlen(pTagStr));

                g_sysMon->printf("GET_TEST_RESULT: %s-%s\r", g_sysMon->getFailEventMsg(eventId), _selfTest->_testInfo[int(test)].subTest[i].msg );

              }
            }

            if( status == SelfTest::Passed || status == SelfTest::Pending )
            {
              response.clear();
              snprintf(holdStr, sizeof(holdStr),"%d", status);
              response.setStrVal(holdStr, strlen(holdStr));
              if( status == SelfTest::Passed )
              {
                snprintf(holdStr, sizeof(holdStr),"%s", "Passed");
              }
              else
              {
                snprintf(holdStr, sizeof(holdStr),"%s", "Pending");
              }
              response.addStrVal(holdStr, strlen(holdStr));
              g_sysMon->printf("GBR: Test:%u % s\r",test, holdStr );
            }

          }
          break;
          case Cmd::ENABLE_MPU:
          {
            /* sudo sbc -l sys 0 emp */
            _enableMemoryProtectionUnit = true;
            enableMemoryProtectionUnit();
            break;
          }
          case Cmd::GET_MPU_ENABLED_STATUS:
          {
            /* sudo sbc -l sys 0 gmes */
            response.addIntVal( _enableMemoryProtectionUnit ? 1 : 0 );
            break;
          }
          case Cmd::TEST_MPU:
          {
            #ifdef ENABLE_MPU_TEST
            /* sudo sbc -l sys 0 tmpu */
            /* Intentionally dereference a null pointer to verify the MPU
             * raises a MemManage fault. Only valid after ENABLE_MPU has
             * been called; without the MPU enabled this should not HardFault
             * but it might do some undefined behavior */

            /*
                add test for MPU here, but remove it once testing completes,
                nullptr dereferences should not be left in production code
            */
            #else
            err = Cmd::COMMAND_DISABLED;
            #endif
            break;
          }
          default:
          {
            err = Cmd::INVALID_CMD_NAME;
            break;
          }
          
      }
      break;
      }

    // roaster commands
    case Cmd::ROASTER:
      switch (cmdName) {
        char buf[100];
        case Cmd::GET_ROAST_STATE:
          response.addIntVal(this->state());
          break;
        case Cmd::GET_HOPPER_STATUS:
          response.addIntVal(_beanLoad->hopperPresent());
          break;
        case Cmd::GET_BEAN_DROP_STATUS:
          if( _beanDrop ){
            response.addIntVal(_beanDrop->status() );
          }
          break;
        case Cmd::GET_HOPPER_BEAN_STATUS:
          response.addIntVal( _beanLoad->getHopperStatus() );
          break;

        case Cmd::BYPASS_STATUS:
          {
            if( Config::ctlBoard() && _bypass ){
              response.addIntVal(_bypass->target());
              response.addIntVal(_bypass->position());
              response.addIntVal(_bypass->decoder());
            }
          }
            break;
        case Cmd::GET_COOLER_BLOWER_STATUS:
          {
            if( _coolerBlower ){
              response.addIntVal( _coolerBlower->isMotorHealthy());
            }
            else{
              err = Cmd::COMMAND_DISABLED;
              g_sysMon->printf("cooler blower not found\r");
            }
          }
          break;
        case Cmd::GET_COOLER_BLOWER_RPM:
          {
            if( _coolerBlower ){
              float retVal = 0.0;
              _coolerBlower->getRPM( retVal );
              response.addIntVal( int(retVal + 0.5) );
            }
            else{
              err = Cmd::COMMAND_DISABLED;
              g_sysMon->printf("cooler blower not found\r");
            }
          }
          break;
        case Cmd::SET_HOPPER_BEAN_STATUS:
          {
            // Must not allow changing the state if not enabled
            bool newState = bool(cmd.param(0)->intValue());
            if( not _beanLoad->hopperPresent() ){
              // If no hopper, must set it to false
              newState = false;
            }
            _beanLoad->beansConfirmedInHopper( newState );
            g_sysMon->printf("beansConfirmedInHopper set to %s\r", newState ? "TRUE" : "FALSE" );
          }
          break;

        case Cmd::SET_ROAST_SERVO_STATE:                           // +JME
          switch (cmd.param(0)->intValue()) {
          case 1:
            _autoControl->mode(AutoControl::AUTO);
            setAutoControl(_autoControl, this->state());
            g_sysMon->printf("RST->SSS: AUTO\r");
            break;
          case 2:
            _autoControl->mode(AutoControl::MANUAL_ROAST);
            setAutoControl(_autoControl, this->state());
            g_sysMon->printf("RST->SSS: MANUAL_ROAST\r");
            break;
          default:
            err = Cmd::INVALID_PARAM;
            break;
          }
          break;

        case Cmd::SET_ROAST_STATE:
          err = cmdStateChange(
              Kiosk::E_States( cmd.param(0)->intValue() )
              , false
              );
          break;

        case Cmd::BEGIN_ROAST:
          err = cmdStateChange( Kiosk::ST_PREHEAT, false );
          break;

        case Cmd::BEGIN_GENERIC_PREHEAT:
            err = cmdStateChange( Kiosk::ST_PREHEAT, true );
          break;

        case Cmd::GET_HEAT_TEMP:
          response.addIntVal(int(_roaster->preheatTarget() + 0.5));
          break;
        case Cmd::SET_HEAT_TEMP:
          {
            float tempC = float( cmd.param(0)->intValue() );
            _roaster->setpreheatTarget( tempC );
            g_sysMon->printf("Set preheat target command received: %5.1fF\r", float(Units::degCtoF(tempC)) );
          }
          // update preheat temperature on the fly? DMD
          break;
        case Cmd::SET_FINAL_ROAST_TEMP:
          {
            float tempC = float( cmd.param(0)->intValue() );
            _finalRoastTemp  = tempC;
            _roastLimiter->setFinalRoastTemp(_finalRoastTemp);
            g_sysMon->printf("Set finalRoastTemp command received: %5.1fF\r", float(Units::degCtoF(tempC)) );
          }
          break;
        case Cmd::SET_HEAT_WAIT_S:
          _options->preheatRampWaitSeconds(cmd.param(0)->intValue());
          g_sysMon->printf("Set Heat Wait Seconds %ds received\r",
              cmd.param(0)->intValue() );
          break;
        case Cmd::GET_HEAT_WAIT_S:
          response.addIntVal(_options->preheatRampWaitSeconds());
          break;
        case Cmd::GET_BEAN_WT:
          response.addIntVal(_roaster->weight());
          break;
        case Cmd::SET_BEAN_WT:
          _roaster->weight(cmd.param(0)->intValue());
          break;
        case Cmd::GET_HISTORY_SIZE:
          response.addIntVal(Roaster::MaxRecords);
          break;
        case Cmd::GET_ROAST_PROFILE:
        case Cmd::GET_ROAST_PROFILE_10X:
          {
            recordNum = cmd.param(0)->intValue();
            int   time  = 0;
            float tempC = 0.0;
            ProfileError error = _roaster->getProfile(recordNum, time, tempC);
            response.addIntVal(time);
            if( Cmd::GET_ROAST_PROFILE_10X == cmdName ){
              response.addIntVal(int(tempC * 10.0));
            }else{
              // Round in case data
              response.addIntVal(int(tempC + 0.5)); // Round in case was
            }
            if(ProfileError::Success != error){
              err = Cmd::INVALID_PARAM;
            }
          }
          break;
        case Cmd::GET_ROAST_INFO:
          recordNum = cmd.param(0)->intValue();
          {
            Stats *_stats;
            _stats = 0 == recordNum ? _statsDrop : _statsRoast;
            response.addIntVal(int(100.0 * _stats->rootMeanSquare()));
            response.addIntVal(int(100.0 * _stats->mean()));
          }
          break;
        case Cmd::LOG_ROASTER_OPTIONS:
          _options->print(_options->roaster());//Print the currrent roaster options
          break;
        case Cmd::SET_ROAST_PROFILE:
        case Cmd::SET_ROAST_PROFILE_10X:
          {
            float tempC = float(cmd.param(2)->intValue());
            if( Cmd::SET_ROAST_PROFILE_10X == cmdName ){
              tempC /= 10.0;
            }
            recordNum = cmd.param(0)->intValue();
            int time  = cmd.param(1)->intValue();
            if( ProfileError::Success != _roaster->setProfile(recordNum, time, tempC) ){
              err = Cmd::INVALID_PARAM;
            }
            _srpCount++;
            if( testModeActive(TestMode::LogRoastCurveDownload) ){
              g_sysMon->printf( "mem[%3d]:temp=%5.1f,time=%2d\r",
                  recordNum, Units::fDegCtoF(tempC), time );
            }
            if(0 == time ){
              _finalRoastTemp = tempC;
              _roastLimiter->setFinalRoastTemp(_finalRoastTemp);
              snprintf(buf, sizeof(buf), "finalRoastTemp = %dF\r",
                  Units::degCtoF(_finalRoastTemp) );
              g_sysMon->printf(buf);
            }
          }
          break;
        case Cmd::GET_VALUE:
          response.addIntVal(roastReady());
          break;
        case Cmd::GET_ROAST_TICK:
          response.addIntVal(_roaster->tick());
          break;
        case Cmd::GET_COOL_TIME_REMAINING:
          response.addIntVal(this->appCoolTimer());
          break;
        case Cmd::BEAN_LOAD_STATUS:
          response.addIntVal(_beanLoad->status());
          break;
        case Cmd::GET_ROAST_TEMP_CTL:
          response.addIntVal(int(_terminateRoastOnTemperature));
          break;
        case Cmd::SET_ROAST_TEMP_CTL:
          _terminateRoastOnTemperature = bool(cmd.param(0)->intValue());
          break;
        case Cmd::SET_ROAST_PREHEAT_COEFFICIENTS:
          _preheatCoefficients[0] = cmd.param(0)->intValue();
          _preheatCoefficients[1] = cmd.param(1)->intValue();
          _roastLimiter->setCoefficients( _preheatCoefficients[0], _preheatCoefficients[1] );
          snprintf(buf, sizeof(buf), "c1 = %d, c2 = %d\r", _preheatCoefficients[0], _preheatCoefficients[1] );
          g_sysMon->printf( buf );
          break;
        case Cmd::SET_ROAST_MAIN_BLOWER_MAX:
          _maxRoastVFDfreq  = 10 * cmd.param(0)->intValue();
          _maxManualVFDfreq = 10 * cmd.param(0)->intValue();
          snprintf( buf, sizeof(buf), "SET_ROAST_MAIN_BLOWER_MAX = %d\r",
              (_maxRoastVFDfreq + 5) / 10 );
          g_sysMon->printf( buf );
          break;
        case Cmd::GET_ROAST_MAIN_BLOWER_MAX:
          response.addIntVal( (_maxRoastVFDfreq + 5) / 10 );
          break;
        case Cmd::GET_ROAST_SERVO_TEMP:
          {
            uint32_t temp = uint32_t(_roastLimiter->tempC());
            response.addIntVal(0);  // success
            response.addIntVal( int(2.0 * _roastLimiter->tempC()) );
          }
          break;
        case Cmd::GET_ROAST_TEMP_SENSOR:
          response.addIntVal(int(_roastTempSensor->name()));

          break;
        case Cmd::SET_ROAST_TEMP_SENSOR:
          {
            TempSensor::Name name = TempSensor::Name( cmd.param(0)->intValue() );
            switch (name){
              case TempSensor::TEMP_DRUM_REAR:
                _roastTempSensor = _tempSensor[name];
                g_sysMon->printf("roast TC set to Rear\r");
                break;
              case TempSensor::TEMP_FRONT_BEAN_PROBE:
                _roastTempSensor = _tempSensor[name];
                g_sysMon->printf("roast TC set to Front\r");
                break;
              default:
                err = Cmd::INVALID_PARAM;
                g_sysMon->printf("invalid roast TC!!!\r");
                break;
            }
          }
          break;
        case Cmd::SET_ENABLE_B2B:
          if( Constants::permitBackToBackRoasts(Config::id()) ){
            _enableBackToBackRoasts = cmd.param(0)->intValue();
          }
          break;
        case Cmd::GET_ENABLE_B2B:
          response.addIntVal(_enableBackToBackRoasts);
          break;
        case Cmd::GET_ROAST_OPTIONS:
          response.addIntVal(_options->roaster());
          break;

        case Cmd::SET_ROAST_OPTIONS:
          {
            _options->roaster(cmd.param(0)->intValue());
            this->roasterOptionsChange();
          }
          break;

        case Cmd::SET_INDIVIDUAL_ROAST_OPTIONS:
          {
            int newOptions = _options->roaster();
            cmd.param(1)->intValue() ? \
               newOptions |= cmd.param(0)->intValue() : \
               newOptions &= ~cmd.param(0)->intValue() ;

            _options->roaster(newOptions);
            this->roasterOptionsChange();
          }
          break;

        case Cmd::SET_ROAST_ID:
          strcpy( (char *) _roastID,cmd.param(0)->string() );
          g_sysMon->printf("Roast ID Received:  %s\r",_roastID);
          break;
        case Cmd::GET_ROAST_ID:
          response.addStrVal(const_cast<char*>(_roastID),strlen(const_cast<char*>(_roastID)));
          break;

        case Cmd::SET_MANUFACTURING_DATE:
          {
            char str[12] {'\0'};
            strcpy( str, cmd.param(0)->string() );
            g_sysMon->printf("SMD input: %s\r", str );
            if( Config::setMfgDateStrOK( str ) )
            {
              Config::getMfgDateStr( str, sizeof(str) );
              g_sysMon->printf("Manufacturing Date set to %s\r", str );
            }
            else
            {
              g_sysMon->printf("Unable to set Manufacturing Date: %s\r", str );
              err = Cmd::INVALID_PARAM;
            }
          }
          break;
        case Cmd::GET_MANUFACTURING_DATE:
          {
            char str[12];
            Config::getMfgDateStr( str, sizeof(str) );
            response.addStrVal(str, strlen(str));
          }

          break;

        case Cmd::GET_ROAST_PROFILE_VALID:
          response.addIntVal(_roaster->roastCurveValid());
          break;

        case Cmd::GET_ROAST_PREHEAT_STATUS:
          {
            char const * str {
              preheatStatusStr(preheatStatus())
            };
            response.addStrVal(str, strlen(str));
          }
          break;

        case Cmd::GET_ROAST_PREHEAT_TIME:
          if(   Kiosk::Heating == preheatStatus()
            ||  Kiosk::Cooling == preheatStatus()
            ){
            response.addIntVal(
                _options->preheatTimeEstimateS(
                  _roaster->preheatTarget(),
                  _roastLimiter->tempC(),
                  _heatingTick)
                );
          }else{
            response.addIntVal( 0 );
          }
          break;

        case Cmd::GET_PREHEAT_TIMEOUT_S:
          response.addIntVal( _preheatTimeoutDownS );
          break;

        case Cmd::GET_PREHEAT_READY_STATUS:
          response.addIntVal(  not g_sysMon->isRoasterInCriticalFailure( EventSeverity::PreheatBlocked, false )
                            && Kiosk::ST_READY == this->state()
                            );
          break;

        case Cmd::GET_TRAY_STATUS:
        /* bcp 0 gts */
          response.addIntVal(_tray->getStatus());
          break;
        case Cmd::EMPTY_TRAY:
        /* bcp 0 et */
          g_sysMon->printf("Empty Tray command received\r");
          _tray->empty();
          break;

        case Cmd::GET_CHAFF_STATUS:
          response.addStrVal("Not Implemented");
          break;
        case Cmd::GET_ROAST_INLET_ADJUST:
          for( int item = 0; item < int(InletAdjust::NumItems); item++ )
          {
            response.addIntVal( InletAdjust::getReg( InletAdjust::InletAdj(item) ) );
          }
          break;

        case Cmd::SET_ROAST_INLET_ADJUST:
          for( int item = 0; item < int(InletAdjust::NumItems); item++ )
          {
            InletAdjust::setReg( InletAdjust::InletAdj(item), cmd.param(item)->intValue() );
          }
          g_nvStore->commit(); // Commit them all
          break;

        case Cmd::ROAST_INLET_ADJUST_MODE_SET:
          // write a new mode without disturbing the other parameters, useful
          // to disable and reenable without repeating all of the parameters.
          InletAdjust::setReg( InletAdjust::Mode, cmd.param(int(InletAdjust::Mode))->intValue() );
          g_nvStore->commit();
          break;


        case Cmd::GET_INPUT_VOLTAGE:
          // Report vIn
          response.addIntVal( _acVoltage->vIn() );
          break;

        case Cmd::SET_INPUT_VOLTAGE:
          // Set Vin
          _acVoltage->setVin( cmd.param(0)->intValue() );
          g_sysMon->printf( MsgType::INFO, "AC Input Voltage Set to %d\r", _acVoltage->vIn() );
          break;

        case Cmd::RESET_ACVOLTAGE:
          _acVoltage->resetMeasurementState();
          g_sysMon->printf( MsgType::INFO, "AcVoltage::reset()\r" );
          break;

        case Cmd::GET_BOARD_REVISION:
          {
            char str[20] = "";

            snprintf( str, sizeof(str) - 1, "%d", Config::boardRev() );
            response.setStrVal( str, strlen(str) );

            strcpy( str, Config::boardRevStr() );
            response.addStrVal( str, strlen(str) );
          }
          break;
        case Cmd::TOGGLE_PREHEAT_LOGGING:
        {
          err = Cmd::COMMAND_DISABLED;
          /* usage: BCP 0 TPL */
          if (_ST_Preheat)
          {
            response.addIntVal( _ST_Preheat->toggleLogging() );
            err = Cmd::OK;
          }

          break;
        }

        default:
          err = Cmd::INVALID_CMD_NAME;
      }
      break;
    

    case Cmd::HEATER:
      switch (cmdName) {
        case Cmd::GET_PID_PARAMETERS:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
              _pids[unitNum]->getParams(kp,ki,kd);
              break;
            case 0:
            default:
              err = Cmd::INVALID_UNIT_NUM;
              break;
          }
          response.addIntVal(kp);
          response.addIntVal(kd);
          response.addIntVal(ki);
          break;
        case Cmd::SET_PID_PARAMETERS:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
              _pids[unitNum]->setParams(
                cmd.param(0)->intValue(),
                cmd.param(2)->intValue(),
                cmd.param(1)->intValue()
                );
              break;
            case 0:
            default:
              err = Cmd::INVALID_UNIT_NUM;
              break;
          }
          break;
        case Cmd::SET_PID_KP:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
              _pids[unitNum]->getParams(kp,ki,kd);
              _pids[unitNum]->setParams(
                cmd.param(0)->intValue(),
                ki,
                kd
                );
              break;
            case 0:
            default:
              err = Cmd::INVALID_UNIT_NUM;
              break;
          }
          break;
        case Cmd::SET_PID_KD:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
              _pids[unitNum]->getParams(kp,ki,kd);
              _pids[unitNum]->setParams(
                kp,
                ki,
                cmd.param(0)->intValue()
                );
              break;
            case 0:
            default:
              err = Cmd::INVALID_UNIT_NUM;
              break;
          }
          break;
        case Cmd::SET_PID_KI:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
              _pids[unitNum]->getParams(kp,ki,kd);
              _pids[unitNum]->setParams(
                kp,
                cmd.param(0)->intValue(),
                kd
                );
              break;
            case 0:
            default:
              err = Cmd::INVALID_UNIT_NUM;
              break;
          }
          break;
        case Cmd::SET_PID_COEFFICIENTS:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
              _pids[unitNum]->setPIDCoefficients(
                cmd.param(0)->intValue(),
                cmd.param(1)->intValue(),
                cmd.param(2)->intValue()
                );
              break;
            case 0:
            default:
              err = Cmd::INVALID_UNIT_NUM;
              break;
          }
          break;
        case Cmd::GET_PID_COEFFICIENTS:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
              _pids[unitNum]->getParams(kp,ki,kd);
              break;
            case 0:
            default:
              err = Cmd::INVALID_UNIT_NUM;
              break;
          }
          response.addIntVal(kp);
          response.addIntVal(ki);
          response.addIntVal(kd);
          break;
        case Cmd::SET_EXP_PERR_MULT:
          _roastLimiter->pErrMult( cmd.param(0)->intValue() );
          break;
        case Cmd::SET_EXP_FEED_FORWARD:
          _roastLimiter->kFeedForward( cmd.param(0)->intValue() );
          break;
        case Cmd::SET_CONTACTOR:
          _highVoltage->heaterPowerEnable(cmd.param(0)->intValue() );
          break;
        case Cmd::GET_CONTACTOR:
          if( Config::sr1Bd() )
          {
            response.addIntVal( _highVoltage->heaterRelayStatus() ); //Contactor ON/OFF returns 0/1
          }
          else
          {
            // This doesn't seem right, but don't want to change control boar operation
            response.addIntVal((_opto[SELF_TEST_CONT_MOMTRY] != nullptr) ? not _opto[SELF_TEST_CONT_MOMTRY]->logic() : 0 ); //Contactor ON/OFF returns 0/1
          }
          break;
#if SERVOHISTORY
        case Cmd::GET_HISTORY_SIZE:
          response.addIntVal(_servoHistory->size());
          break;
        case Cmd::GET_HISTORY_RECORD:
          recordNum = cmd.param(0)->intValue();
          svHistRecord = _servoHistory->getRecord(recordNum);
          response.addIntVal(svHistRecord->time_us);
          response.addIntVal(svHistRecord->refPos);
          response.addIntVal(svHistRecord->pos);
          response.addIntVal(svHistRecord->pwm);
          break;
#endif
        case Cmd::SET_HEAT_TEMP:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
                _pids[unitNum]->setTarget(cmd.param(0)->intValue());
                g_sysMon->printf("Unit %d set target to %dF\r", unitNum, Units::degCtoF(float(cmd.param(0)->intValue())) );
              break;
            default:
              break;
          }
          break;
        // Big hack here. Though the old code use the max temp to limit the output of the
        // limiters, they stored the max temp in the limited controller. This just
        // redirects max temp to the correct limiter (to limit the output).
        case Cmd::SET_HEAT_MAX_TEMP:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
            default:
              break;
          }
            _pids[unitNum]->setMaxTemp(cmd.param(0)->intValue());
          break;
        case Cmd::GET_HEAT_TEMP:
          switch(unitNum){
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
            case PID::AIR_CONTROLLER:
              if(_pids[unitNum]){
                response.addIntVal(int(_pids[PID::Name(unitNum)]->getTarget() + 0.5));
              }
              break;
            default:
              break;
          }
          break;
        case Cmd::GET_HEAT_MAX_TEMP:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
              break;
          }
          if(_pids[unitNum]){
            response.addIntVal(int(_pids[PID::Name(unitNum)]->getMaxTemp() + 0.5));
          }
          break;
        case Cmd::GET_HEAT_DUTY_CYCLE:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
              response.addIntVal( _airHeaterPwm->getDutyCycle() );
              break;
            default:
                break;
          }
          break;
        case Cmd::SET_HEAT_DUTY_CYCLE:
          if( Constants::allowManualHeaterControl(Config::id()) )
          {
            switch(unitNum){
              case PID::AIR_CONTROLLER:
                _airHeaterPwm->setDutyCycleAPI(cmd.param(0)->intValue() );
                break;

              default:
                break;
            }
          }else{
            err = Cmd::COMMAND_DISABLED;
          }
          break;

        case Cmd::SET_HEAT_PID_CONTROL:
          if( Constants::allowManualHeaterControl(Config::id()) )
          {
            switch(unitNum){
              case PID::AIR_CONTROLLER:
                _airHeaterPwm->setExternalHeaterControl(bool(cmd.param(0)));
                break;

              default:
                break;
            }
          }else{
            err = Cmd::COMMAND_DISABLED;
          }
          break;

        case Cmd::GET_HEAT_TARGET_TEMP:
          if(_pids[unitNum]){
            response.addIntVal(int(_pids[PID::Name(unitNum)]->getTarget() + 0.5));
          }
          break;
        case Cmd::SET_HEAT_MAX_POWER:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
              break;
            default:
              break;
          }
          if(_pids[unitNum]){
            _pids[PID::Name(unitNum)]->setMaxDutyCycle(10*(cmd.param(0)->intValue()));
          }
          break;
        case Cmd::GET_HEAT_MAX_POWER:
          switch(unitNum){
            case PID::AIR_CONTROLLER:
              break;
            default:
              break;
          }
          if(_pids[unitNum]){
            response.addIntVal((_pids[PID::Name(unitNum)]->getMaxDutyCycle())/10);
          }
          break;
        case Cmd::GET_LIMITER_MAX_DUTY_CYCLE:
          switch(unitNum){
            case PID::ROAST_LIMITER:
            case PID::BLOWER_LIMITER:
              if(_pids[unitNum]){
                response.addIntVal(_pids[PID::Name(unitNum)]->getMaxDutyCycle());
              }
              break;
            default:
              break;
          }
          break;
        case Cmd::SET_HEAT_AC_POWER:
          _highVoltage->heaterPowerEnable( bool(cmd.param(0)->intValue()) );
          break;

        case Cmd::GET_HEAT_AC_POWER:
          response.addIntVal( int( _highVoltage->heaterRelayStatus() ));
          break;
        case Cmd::TOGGLE_HEATER_LOGS:
        {
          /* 
              responds true if heater logs have been enabled, false if disabled
              sudo sbc -l htr 0 tghl
          */
          response.addIntVal(_heater->toggleHeaterLogs());
          break;
        }
        case Cmd::SET_HEATER_ON:
        {
          err = Cmd::Error::COMMAND_DISABLED;
          #ifdef DEBUG_HEATER
          if( _heater->setHeaterState( Heater::HeaterState::On) )
          {
            err = Cmd::OK;
          }
          else
          {
            err = Cmd::Error::OPERATION_FAILED;
          }
          #endif

          break;
        }
        case Cmd::SET_HEATER_OFF:
        {
          err = Cmd::Error::COMMAND_DISABLED;
          #ifdef DEBUG_HEATER
          if( _heater->setHeaterState( Heater::HeaterState::Off) )
          {
            err = Cmd::OK;
          }
          else
          {
            err = Cmd::Error::OPERATION_FAILED;
          }
          #endif
          break;
        }
#if SERVOHISTORY
        case Cmd::START_HISTORY:
          captureStartOfMove = !cmd.param(0)->intValue();
          freqDivisor = cmd.param(1)->intValue();
          _servoHistory->start(unitNum, captureStartOfMove, freqDivisor);
          break;
        case Cmd::STOP_HISTORY:
          _servoHistory->stop();
          break;
#endif

        default:
          err = Cmd::INVALID_CMD_NAME;
          break;
      }
      break;

    case Cmd::BLU:
    {
      BluLoader::Commands bluCmd = BluLoader::IGNORED;
      switch (cmdName) {
        case Cmd::BLU_RESET:
          bluCmd = BluLoader::RESET;
          response.addIntVal(0);
          break;                    
        case Cmd::BLU_GET_WEIGHT:
          {
            bluCmd = BluLoader::IGNORED;
            // respond with cached value
            g_sysMon->printf(MsgType::INFO, "BLU command received: get cached weight \r");
            char str[10];
            snprintf(str, sizeof(str), "%3.1f", _bluLoader->getWeight());
            response.addStrVal(str, strlen(str));
          }
          break;               
        case Cmd::BLU_LOAD_BEANS_INTO_HOPPER:
          if(!this->_beanLoad->beanHopperStatusUnknown() && \
             !this->_beanLoad->beansConfirmedInHopper() && \
             !(Kiosk::RoasterHotTest & _testMode ))
          {
            bluCmd = BluLoader::LOAD_BEANS_INTO_HOPPER;
          }
          else {
            g_sysMon->printf(MsgType::INFO, "BLU load command received but hopper is full or unknown (or HotTestMode is active) \r");
            err = Cmd::COMMAND_BLOCKED_BY_STATUS;
          }
          response.addIntVal(0);
          break;
        case Cmd::BLU_GET_VERSION:
          {
            bluCmd = BluLoader::IGNORED;
            // respond with cached value
            char str[40];
            snprintf(str, sizeof(str), "%s", _bluLoader->version());
            response.addStrVal(str, strlen(str));
          }
          break;              
        case Cmd::BLU_TARE_SCALE:
          bluCmd = BluLoader::TARE_SCALE;
          response.addIntVal(0);
          break;               
        case Cmd::BLU_CALIBRATE_SCALE:
          bluCmd = BluLoader::CALIBRATE_3KG;
          response.addIntVal(0);
          break;               
        case Cmd::BLU_PURGE_CHUTE:
          bluCmd = BluLoader::PURGE_CHUTE;
          response.addIntVal(0);
          break;
        case Cmd::BLU_CHANGE_BEANS:
          bluCmd = BluLoader::CHANGE_BEANS;
          response.addIntVal(0);
          break;              
        case Cmd::BLU_STOP:
          bluCmd = BluLoader::STOP;
          response.addIntVal(0);
          break;                     
        case Cmd::BLU_EXIT_BEANS_FROM_TRAY:
          bluCmd  = BluLoader::EXIT_BEANS_FROM_TRAY;
          response.addIntVal(0);
          break;
        case Cmd::BLU_SHAKE_TRAY:
          if ( this->_bluCoolingTrayStepperGate != nullptr ){
              this->_bluCoolingTrayStepperGate->levelBeans();
              g_sysMon->printf(MsgType::INFO, "BLU command received, tray level shake\r");
          }
          bluCmd = BluLoader::IGNORED;
          response.addIntVal(0);
          break;
        case Cmd::BLU_WAKE_TRAY_MOTOR:
          if ( this->_bluCoolingTrayStepperGate != nullptr ){
              this->_bluCoolingTrayStepperGate->goToHomePosition();
              g_sysMon->printf(MsgType::INFO, "BLU command received, wake cooling tray motor\r");
          }
          bluCmd = BluLoader::IGNORED;
          response.addIntVal(0);
          break;            
        case Cmd::BLU_TRAY_OPEN:
          if ( this->_bluCoolingTrayStepperGate != nullptr ){
              this->_bluCoolingTrayStepperGate->openManually();
              g_sysMon->printf(MsgType::INFO, "BLU command received, manual tray open\r");
          }
          bluCmd = BluLoader::IGNORED;
          response.addIntVal(0);
          break;            

        case Cmd::BLU_TRAY_CLOSE:
          if ( this->_bluCoolingTrayStepperGate != nullptr ){
              this->_bluCoolingTrayStepperGate->closeManually();
              g_sysMon->printf(MsgType::INFO, "BLU command received, manual tray close\r");
          }
          bluCmd = BluLoader::IGNORED;
          response.addIntVal(0);
          break;            

        case Cmd::BLU_GET_TRAY_STATUS:
          if ( this->_bluCoolingTrayStepperGate != nullptr ){
            response.addIntVal(0);
            response.addIntVal(static_cast<int>(_bluCoolingTrayStepperGate->getTrayStatus()));
          }
          bluCmd = BluLoader::IGNORED;
          break;            
        case Cmd::BLU_GET_AUTOLOADER_PRSNT:
          // cmd = BluLoader::GET_HARDWARE_CONFIG;
          bluCmd = BluLoader::IGNORED;
          response.addIntVal(static_cast<int>(_bluLoader->bulkLoaderPresent()));
          break;      
        case Cmd::BLU_GET_COLLECTOR_PRSNT:
          bluCmd = BluLoader::IGNORED;
          // cmd = BluLoader::GET_CHAFF_CONFIG;
          response.addIntVal(static_cast<int>(_bluLoader->autoCollectorPresent()));
          break;         

        case Cmd::GET_TRAY_HOME_OFFSET:
          {
            uint32_t homeOffset;
            if (_nvStore->read( NvStore::Int_BluTrayHomeOffset, homeOffset ) == NvError::Success){
              response.addIntVal(homeOffset);
            }
            else{
              g_sysMon->printf(MsgType::INFO, "failed to read user defined autocollector home position offset from nvStore\r" );
            }
          }
          break;

        case Cmd::SET_TRAY_HOME_OFFSET:
          {
            int32_t homeOffset {cmd.param(0)->intValue()};
            if( _nvStore->write( NvStore::Int_BluTrayHomeOffset, homeOffset,  true) != NvError::Success){
              g_sysMon->printf(MsgType::INFO, "failed to write autocollector home position offset to nvStore\r" );
            }
            else {
              g_sysMon->printf(MsgType::INFO, "autocollector home offset set to %d\r", homeOffset);
              if ( this->_bluCoolingTrayStepperGate != nullptr ){
                this->_bluCoolingTrayStepperGate->closeToSensorHome();
              }
            }
            
          }
          break;

        default:
          err = Cmd::INVALID_CMD_NAME;
          break;
      }
      if (err == Cmd::OK && bluCmd != BluLoader::IGNORED ){ 
          g_sysMon->printf(MsgType::INFO, "BLU command sent: %s \r", BluLoader::bluCommandStr[bluCmd]);
          _bluLoader->sendCommand(bluCmd);
          // bluResponseStr = _bluLoader->sendCommandAndGetResponseBlocking(cmd, 400);
          // response.addStrVal(bluResponseStr,strlen(bluResponseStr));
      }
      break;

    }
    default:
      err = Cmd::INVALID_MODULE;
      break;
  }
  response.setErrorCode(err);
}

void Kiosk::resetProcessor() {
  _delayTimer->delay_ms(2000);
  HAL_NVIC_SystemReset();
}

void Kiosk::shutDownSystem() {

  g_sysMon->printf("shutDownSystem()\r");
  // wait -- this gives host PC time to do any clean up before it loses power
  _delayTimer->delay_ms(_systemShutdownDelay_sec * 1000);

  // The program will die during the following delay loop.
  _delayTimer->delay_ms(2000);

  // wait for PC and modem to fully go down; then kill processor (kill self)
  //   when it begins running again it will bring up PC and modem
  _delayTimer->delay_ms(5000);
  this->resetProcessor();
}

void
Kiosk::setAutoControl(AutoControl *autoControl, Kiosk::E_States state){
  switch(state){
    case Kiosk::ST_READY:
      autoControl->enterReady();
      break;
    case Kiosk::ST_ROAST:
      autoControl->enterRoast();
      break;
    default:
      autoControl->enterOther();
  }
}


void
Kiosk::updateMaxVFDfreq()
{
  int32_t altitude = 0;
  _nvStore->read( NvStore::Int_altitudeFeet, altitude ); // altitude unchanged if read unsuccessful

  _maxRoastVFDfreq              = Constants::RO_VFD_MAX_FREQ(Config::id(), altitude);
  _maxManualVFDfreq             = Constants::MAN_VFD_MAX_FREQ(Config::id(), altitude);
  g_sysMon->printf("Max Roast VFD speed set to %d\r", _maxRoastVFDfreq );
}


// Helper function to get preheat status string
static constexpr const char* getPreheatStatusStr(Kiosk::PreheatStatus status) {
  switch(status) {
    case Kiosk::None:          return "NONE";
    case Kiosk::Cooling:       return "COOLING";
    case Kiosk::Heating:       return "HEATING";
    case Kiosk::Ready:         return "READY";
    case Kiosk::Profile:       return "PROFILE";
    case Kiosk::Hopper:        return "HOPPER";
    case Kiosk::BeansInHopper: return "BEANSINHOPPER";
    case Kiosk::Drop:          return "DROP";
    case Kiosk::Exit:          return "EXIT";
    case Kiosk::TrayProblem:   return "TRAY_ERR";
    default:                   return "UNKNOWN";
  }
}

// Helper to create preheat status string table
template<size_t... Is>
constexpr auto makePreheatStatusStrings(std::index_sequence<Is...>) {
  return std::array<const char*, sizeof...(Is)>{
    getPreheatStatusStr(static_cast<Kiosk::PreheatStatus>(Is))...
  };
}

static constexpr auto preheatStatusStringsArray = makePreheatStatusStrings(
  std::make_index_sequence<Kiosk::PreheatStatusNum>{}
);

static char const * const * _preheatStatusStrings = preheatStatusStringsArray.data();

char const *
Kiosk::preheatStatusStr(PreheatStatus const phStatus){
  if( phStatus < PreheatStatusNum ){
    return _preheatStatusStrings[phStatus];
  }
  return _preheatStatusStrings[PreheatStatus::None];
}

bool Kiosk::roastReady()
{ 
  return (this->_ST_Preheat->getInternalState() == ST_PREHEAT_StateMachine::State::ROAST_READY);
  // return StRoastReady == _roastReady
  //   || _forceRoastReady
  //   ;
};

Kiosk::PreheatStatus
Kiosk::preheatStatus(){
  // Only meaningful if in preheat
  if( this->state() != Kiosk::ST_PREHEAT ){
    return Kiosk::None;
  }

  // If we are not roast ready, we're either in heating or cooling
  if( not roastReady() ){
    if( 0 == _heatingTick ){
      return Kiosk::Cooling;
    }else{
      return Kiosk::Heating;
    }
  }


  // In preheat with roast ready, now see if we have any issues
  if( not _roaster->roastCurveValid() ){
    return Kiosk::Profile;
  }
  if( not (_beanDrop->status() == BeanGate::Closed) ){
    return Kiosk::Drop;
  }

  // bypass tray and hopper checks if in HotTestMode and go into roast
  if( Kiosk::RoasterHotTest & this->_testMode ){
    return Kiosk::Ready;
  }

  if( _tray->getStatus() == CoolingTray::PresentFull || _tray->getStatus() == CoolingTray::NotPresent ){
    // can't start roast with full cooling tray
    return Kiosk::TrayProblem;
  }

  if( not _beanLoad->beansConfirmedInHopper() ){
    return Kiosk::BeansInHopper;
  }

  // No problems, so we are simply in roast ready
  return Kiosk::Ready;
}

bool
Kiosk::testModeActive(TestMode const testModeMask){
  return 0 != (_testMode & testModeMask);
}

void
Kiosk::testModeChange(){
  int tmpInt = ~SaveTestMode2NVStore & _testMode; // since _testMode is volatile
  g_sysMon->printf("testMode: 0x%04x(%d)\r", tmpInt, tmpInt );
  testModePrintf( _testMode );

  // main blower test
  if( doMainBlowerTest() ){
    _roastLimiter->disableLimiterSetTarget();
    _mainBlower->setMaxSpeed(670);
    //_blowerLimiter->disableLimiterSetTarget();
  }

  // Bypass Debug
  _bypass->setDebugMode( testModeActive(BypassDebugMode) );

  // Erase the Nonvolatile Register Flash
  if( testModeActive(EraseNvRegFlash) ){
    if( _nvStore->eraseFlash() == NvError::Success ){
      g_sysMon->printf("Flash register erase succeeded\r");
      _testMode &= ~EraseNvRegFlash;   // Erase succeeded, so clear the flag
    }else{
      g_sysMon->printf("Flash register erase failed\r");
    }
  }

  // interlock enable control (set enable true if not DefeatPowerInterlock)
  _interlock->enable( not testModeActive(DefeatPowerInterlock));

  // Save _testMode to NvStore
  if( testModeActive(SaveTestMode2NVStore) ){
    _testMode &= ~SaveTestMode2NVStore; // don't save the save command
    _nvStore->write(NvStore::Int_testMode, static_cast<uint32_t>(_testMode), true );
    g_sysMon->printf("testMode saved to NvStore\r");
  }

  _forceRoastReady = testModeActive(ForceRoastReady);
}


void
Kiosk::testModePrintf( int const testMode ){
    int mask;

    mask = SetFwDebug;
    g_sysMon->printf("%4s 0x%05x(%6d) Set Firmware Debug\r"            ,mask & testMode ? "On" : "", mask , mask );
    mask = EraseNvRegFlash ;
    g_sysMon->printf("%4s 0x%05x(%6d) Erase NvReg Flash\r"             ,mask & testMode ? "On" : "", mask , mask );
    mask = MainBlowerTest ;
    g_sysMon->printf("%4s 0x%05x(%6d) Main Blower Test\r"              ,mask & testMode ? "On" : "", mask , mask );
    mask = LogRoastCurveDownload ;
    g_sysMon->printf("%4s 0x%05x(%6d) Log Roast Curve Download\r"      ,mask & testMode ? "On" : "", mask , mask );
    mask = RoasterHotTest ;
    g_sysMon->printf("%4s 0x%05x(%6d) Roaster Hot Test\r"            ,mask & testMode ? "On" : "", mask , mask );
    mask = ShortCoolCycle ;
    g_sysMon->printf("%4s 0x%05x(%6d) Short Cool Cycle\r"              ,mask & testMode ? "On" : "", mask , mask );
    mask = LogMotorStatusRegisters;
    g_sysMon->printf("%4s 0x%05x(%6d) Log Bldc Status Registers\r"     ,mask & testMode ? "On" : "", mask , mask );
    mask = UnlimitedPreheatTime;
    g_sysMon->printf("%4s 0x%05x(%6d) Unlimited Preheat Time\r"        ,mask & testMode ? "On" : "", mask , mask );
    mask = DefeatPowerInterlock ;
    g_sysMon->printf("%4s 0x%05x(%6d) DefeatPowerInterlock\r"          ,mask & testMode ? "On" : "", mask , mask );
    mask = LogCmdProcessing ;
    g_sysMon->printf("%4s 0x%05x(%6d) Log Command Processing\r"        ,mask & testMode ? "On" : "", mask , mask );
    mask = BatchRoastingTest ;
    g_sysMon->printf("%4s 0x%05x(%6d) Batch Roasting Test\r"           ,mask & testMode ? "On" : "", mask , mask );
    mask = BypassDebugMode ;
    g_sysMon->printf("%4s 0x%05x(%6d) Bypass Debug Mode\r"             ,mask & testMode ? "On" : "", mask , mask );
    mask = CoolBeansInDrumTest ;
    g_sysMon->printf("%4s 0x%05x(%6d) Cool Beans in Drum Test\r"       ,mask & testMode ? "On" : "", mask , mask );
    mask = BypassDisable ;
    g_sysMon->printf("%4s 0x%05x(%6d) Bypass Disable\r"                ,mask & testMode ? "On" : "", mask , mask );
    mask = ForceRoastReady ;
    g_sysMon->printf("%4s 0x%05x(%6d) Force Roast Ready\r"             ,mask & testMode ? "On" : "", mask , mask );
    mask = LogInletSettings ;
    g_sysMon->printf("%4s 0x%05x(%6d) Log Inlet Settings\r"            ,mask & testMode ? "On" : "", mask , mask );
    mask = MimicFrozenMainBlowerChip ;
    g_sysMon->printf("%4s 0x%05x(%6d) Mimic frozen Main Blower Chip\r" ,mask & testMode ? "On" : "", mask , mask );
}

void
Kiosk::roasterOptionsChange(){

  _enableBackToBackRoasts =
    0 != (_options->roaster() & Options::BatchRoasting) &&
    Constants::permitBackToBackRoasts(Config::id());

  g_sysMon->printf("roasterOptions: 0x%04x(%d)\r", _options->roaster(), _options->roaster() );
  _options->print( _options->roaster() );
}

Cmd::Error
Kiosk::cmdStateChange( 
    Kiosk::E_States const stateVal
    , bool const genericPreheat
    )
{
  Cmd::Error  err           {Cmd::OK};
  bool        transitionOK  {false};

  switch( this->state() ){
    case ST_STANDBY:
      transitionOK = (5 < _stateTick);
      break;

    // case ST_READY:
    //   transitionOK = (8 < _stateTick);
    //   break;

    // case ST_RESET:
    //   transitionOK = false;
    //   break;

    default:
      transitionOK          = true;
      break;
  }

  g_sysMon->printf( "Set State to %s Command Received%s\r",
      stateVal < ST_MAX_STATES ? strStates[stateVal] : "Unknown",
      (not _roaster->roastCurveValid() && ST_ROAST == stateVal) ? ", NO ROAST PROFILE!" : "");

  if( transitionOK && stateVal < ST_MAX_STATES ){

    switch( stateVal ){

      case ST_STANDBY:
        _standbyRequestPending = true;
        this->state(stateVal);
        break;

      case ST_INITIALIZE:
        if( not _standbyRequestPending )
        {
          this->state(stateVal);
        }
        break;

      case ST_PREHEAT:
        if( g_sysMon->isRoasterInCriticalFailure( EventSeverity::PreheatBlocked, true ) ){
          g_sysMon->printf("Command %s rejected. Check alerts.\r", strStates[stateVal]);
          err = Cmd::ROASTER_CRITICAL_FAILURE;
        }else{
          _genericPreheat = genericPreheat;
          _roastRequestPending = not genericPreheat;
          this->state(stateVal);
        }
        break;

      case ST_ROAST:
        // Don't go directly to the ROAST state, let the _roastRequestPending do the job
        if( g_sysMon->isRoasterInCriticalFailure( EventSeverity::RoastBlocked, true ) ){
          g_sysMon->printf("Command %s rejected. Check alerts.\r", strStates[stateVal]);
          err = Cmd::ROASTER_CRITICAL_FAILURE;
        }else if( this->state() == ST_PREHEAT ){
          /* Already preheating: SST 5 enters roast on the next loop, conditions or not. */
          _roastRequestPending = true;
          _forceRoastEntry = true;
          g_sysMon->printf("Entering roast now\r");
        }else{
          _roastRequestPending = true;
          g_sysMon->printf("Roast Request Pending\r");
        }
        break;

      case ST_COOL:
        if( this->state() == ST_ROAST )
        {
          _coolRequestPending = true;
          g_sysMon->printf( "Cool Request Pending\r" );
        }else{
          this->state(stateVal);
        }
        break;

      default:
        this->state(stateVal);
        break;
    }
  }else{
    err = Cmd::INVALID_PARAM;
  }
  return err;
}

void
Kiosk::readTcStatusRegisters()
{
  bool LogTcStatusRegisters {false};
  if( LogTcStatusRegisters )
  {
    g_sysMon->printf("TC Status: ");
  }
  for (int i=0; i<TempSensor::SIZE_TEMP_ARRAY; i++){
    //TempSensor::Name name = TempSensor::logList(i);

    if( _tempSensor[TempSensor::Name(i)]->tcExists() )
    {
      int status = _tempSensor[TempSensor::Name(i)]->reg( MCP960x::STATUS ); // units = oF
      _tempSensor[TempSensor::Name(i)]->writeExternalStatus( status );
      if( LogTcStatusRegisters )
      {
        g_sysMon->printf( " 0x%02x,", status ); // units = oF
      };
    }
  }
  if( LogTcStatusRegisters )
  {
    g_sysMon->printf("\r");
  }
}
void Kiosk::controlSystemCoolingFan() {
  bool turnOn = false;   // Determine if the fan should be on

  switch (_currentState) {
    case ST_PREHEAT:
      _preheatToRoastTransition = true;
      turnOn = true;
      break;
    case ST_ROAST:
    case ST_COOL:
      _preheatToRoastTransition = false;
      turnOn = true;
      break;
    case ST_READY:
      if (_preheatToRoastTransition &&
        _stateTick < Constants::roastTimeoutCoolerFanOn_s(Config::id())) {
        turnOn = true;
      } else {
        turnOn = false;
        _preheatToRoastTransition = false;
      }
      break;
    default:
      _preheatToRoastTransition = false;
      turnOn = false;
      break;
  }

  // Only change hardware state if needed
  if(turnOn && !_fanShouldBeOn) {
    _fanShouldBeOn = true;
    _systemCoolingFan2->enable();
    _systemCoolingFan3->enable();
  } else if(!turnOn && _fanShouldBeOn) {
    _fanShouldBeOn = false;
    _systemCoolingFan2->disable();
    _systemCoolingFan3->disable();
  }
}
