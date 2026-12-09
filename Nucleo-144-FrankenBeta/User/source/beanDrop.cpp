#include "beanDrop.h"
#include "systemMonitor.h"

BeanDrop::BeanDrop(TYPE type, 
    Switch * const openSwitch, 
    Switch * const closeSwitch, 
    DigitalOutput * const openValve, 
    DigitalOutput * const enable, 
    DigitalOutput * const puffValve,
    Opto * const isOpen,
    Opto * const isClosed,
    TempSensor *coolerTemp) :
  _type(type),
  _openState(false),
  _openSwitch(openSwitch),
  _closeSwitch(closeSwitch),
  _openValve(openValve),
  _puffValve(puffValve),
  _isOpen(isOpen),
  _isClosed(isClosed),
  _coolerTemp(coolerTemp),
  _pollPeriod_ms(100),
  _enable(enable),
  _tick(-1)
{
  // Validate the pointers are filled in for the type requested
  // UNKNOWN simply means we won't do anything....
  // Do not check for puff valve, cuz any machine may or may not have one,
  //    handle no puff valve by never using nullptrs
  if(   ( (V1_PA_LINEAR_ACTUATOR  == _type) && !(_openSwitch && _closeSwitch) )
    ||  ( (V2_PNEUMATIC           == _type) && !_openValve )
    ||  ( (V3_PA_LINEAR_ACTUATOR  == _type) && !(_openSwitch && _enable) )
    ||  ( (V4_PNEUMATIC_SENSORS   == _type) && !(_openValve && _isOpen && _isClosed) )
    ||  ( (V5_PNEUMATIC_SENSORS_R == _type) && !(_openValve && _isOpen && _isClosed) )
    ||  ( (V6_TEMPERATURE_SENSOR_R== _type) && !(_openValve && _isClosed && _coolerTemp) )
    ||  ( (V7_PYRA_EVT            == _type) && !(_openValve && _coolerTemp) )
    ){
    _type = UNKNOWN;
    g_sysMon->printf("BeanDrop TYPE = %d\r", int(_type) );
  }

  _actionMaxTime = _beanDropActionMaxTime;
};

BeanDrop::BeanDrop(TYPE const type, Switch * const openSwitch, Switch * const closeSwitch, DigitalOutput * const puffValve) :
  BeanDrop::BeanDrop(type, openSwitch, closeSwitch, nullptr, nullptr, puffValve, nullptr, nullptr, nullptr) {}

BeanDrop::BeanDrop(TYPE const type, DigitalOutput * const openValve, DigitalOutput * const puffValve) :
  BeanDrop::BeanDrop(type, nullptr, nullptr, openValve, nullptr, puffValve, nullptr, nullptr, nullptr) {}

BeanDrop::BeanDrop(TYPE const type, Switch * const openSwitch, DigitalOutput * const enable, DigitalOutput * const puffValve) :
  BeanDrop::BeanDrop(type, openSwitch, nullptr, nullptr, enable, puffValve, nullptr, nullptr, nullptr) {}

BeanDrop::BeanDrop(TYPE const type, DigitalOutput * const openValve, DigitalOutput * const puffValve, Opto * const open, Opto * const closed) :
  BeanDrop::BeanDrop(type, nullptr, nullptr, openValve, nullptr, puffValve, open, closed, nullptr) {}

BeanDrop::BeanDrop(TYPE const type, DigitalOutput * const openValve, Opto * const open, Opto * const closed) :
  BeanDrop::BeanDrop(type, nullptr, nullptr, openValve, nullptr, nullptr, open, closed, nullptr) {}

BeanDrop::BeanDrop(TYPE const type, DigitalOutput * const openValve, Opto * const closed, TempSensor * const coolerTemp) :
  BeanDrop::BeanDrop(type, nullptr, nullptr, openValve, nullptr, nullptr, nullptr, closed, coolerTemp) {}

BeanDrop::BeanDrop(TYPE const type) :
  BeanDrop::BeanDrop(type, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr) {}

bool
BeanDrop::execOK(const BeanGate::COMMAND cmd){
  bool retv;
  switch( _type ){
    case V8_SR1_MAIN_BOARD_STEPPER:
      switch(cmd){
        case INIT:
          retv = _beanSlideStepperGate->execOK(BeanSlideStepperGate::INIT);
          break;
        case OPEN:
          retv = _beanSlideStepperGate->execOK(BeanSlideStepperGate::OPEN);
          // _openState = true;
          break;
        case CLOSE:
          retv = _beanSlideStepperGate->execOK(BeanSlideStepperGate::CLOSE);
          // _openState = false;
          break;
        case STOP:
          retv = _beanSlideStepperGate->execOK(BeanSlideStepperGate::STOP);
          break;
        default:
          retv = false;
          break;
      }
      break;
    default:
      switch(cmd){
        case OPEN:
          this->_open();
          retv = true;
          break;
        case INIT:
          this->_init();
          this->_close();
          retv = true;
          break;
        case CLOSE:
          this->_close();
          retv = true;
          break;
        case STOP:
          retv = true;
          break;
        default:
          retv = false;
          break;
      }

  }

  if(retv){
    if( UNKNOWN == _type ){
      g_sysMon->printf("Bean Drop UNKNOWN\r");
    }else{
      switch(cmd){
        case OPEN:
          g_sysMon->printf("Bean Drop Open\r");
          break;
        case CLOSE:
          g_sysMon->printf("Bean Drop Close\r");
          break;
        case INIT:
          g_sysMon->printf("Bean Drop Init\r");
          break;
        case STOP:
          g_sysMon->printf("Bean Drop Stop\r");
          break;
        default:
          break;
      }
    }
  }
  return retv;
}


void
BeanDrop::_init(){

  _pollTimer.mark();

  _tickOpen =    
  _tickAction =
  _tickStart =
  _tickEnd =  
  _tickPuffStart = 
  _tickPuffStop = -2;  // tick == -2 never happens
  
  if(nullptr != _puffValve)
  {
    _tickPuffStart = 1;
    _tickPuffStop = int(( float(Constants::beanDropPuffLength_ms(Config::id()))/float(_pollPeriod_ms))+0.5) + _tickPuffStart;
  }

  switch(_type){
    default:
      g_sysMon->printf( "[BD:ERROR(%dmS)]\r",Constants::beanDropPuffLength_ms(Config::id()));
      break;
    case V1_PA_LINEAR_ACTUATOR:
      _tickOpen =    1;
      _tickAction = (0 < _tickPuffStop ? _tickPuffStop : 1);
      g_sysMon->printf( "[BD:V1(%dmS)]\r",Constants::beanDropPuffLength_ms(Config::id()));
      break;
    case V2_PNEUMATIC:
    case V4_PNEUMATIC_SENSORS:
      _tickOpen =    1;
      _tickAction = (0 < _tickPuffStop ? _tickPuffStop : 1);
      g_sysMon->printf( "[BD:V2(%dmS)]\r",Constants::beanDropPuffLength_ms(Config::id()));
      break;
    case V3_PA_LINEAR_ACTUATOR:
      _tickStart =    1;
      _tickAction =  int(( 1000.0/float(_pollPeriod_ms))+0.5);
      _tickEnd =     int((10000.0/float(_pollPeriod_ms))+0.5);
      g_sysMon->printf( "[BD:V3(%dmS)]\r",Constants::beanDropPuffLength_ms(Config::id()));
      break;
    case V5_PNEUMATIC_SENSORS_R:
    case V6_TEMPERATURE_SENSOR_R:
    case V7_PYRA_EVT:
      _tickOpen =    1;
      _tickAction =  1;
      break;
  }
//#define BD_DEBUG
#ifdef BD_DEBUG
  {
    g_sysMon->printf( "BD_INIT:type=%d, open=%d, start=%d, action=%d, end=%d\r",
                                                 _type, _tickOpen, _tickStart, _tickAction, _tickEnd);
    g_sysMon->printf( "BD_INIT:puffStart=%d, puffEnd=%d\r",
  }
#endif
}


void
BeanDrop::_open(){
  switch(_type){
    case V1_PA_LINEAR_ACTUATOR:
    case V2_PNEUMATIC:
    case V3_PA_LINEAR_ACTUATOR:
    case V4_PNEUMATIC_SENSORS:
    case V5_PNEUMATIC_SENSORS_R:
    case V6_TEMPERATURE_SENSOR_R:
    case V7_PYRA_EVT:
      _tick = 0;                 // startPollTask
      break;
    default:
      break;
  }
  _openState = true;
}

void
BeanDrop::_close(){
  switch(_type){
    case V1_PA_LINEAR_ACTUATOR:
    case V2_PNEUMATIC:
    case V3_PA_LINEAR_ACTUATOR:
    case V4_PNEUMATIC_SENSORS:
    case V5_PNEUMATIC_SENSORS_R:
    case V6_TEMPERATURE_SENSOR_R:
    case V7_PYRA_EVT:
      _tick = 0;                 // startPollTask
      break;
    default:
      break;
  }
  _openState = false;
}

void
BeanDrop::pollTask(){

  if (not _pollTimer.checkAfter_ms(_pollPeriod_ms)) 
  {
    return;
  }
  _pollTimer.mark();  // reset poll timer for gap
  if (0 <= _tick) 
  {
    _tick++;
 
    switch (_type) {
      case V1_PA_LINEAR_ACTUATOR:
        pollStepV1(); 
        break;

      case V2_PNEUMATIC:
      case V4_PNEUMATIC_SENSORS:
      case V5_PNEUMATIC_SENSORS_R:
      case V6_TEMPERATURE_SENSOR_R:
      case V7_PYRA_EVT:
        pollStepPneumatic();
        break;

      case V3_PA_LINEAR_ACTUATOR:
        pollStepV3();
        break;

      default:
        break;
    }

  }

  runAST();

}


void
BeanDrop::pollStepV1(){

  if (_opening()) {  // opening...
    if(_tick == _tickOpen) {  // sync to polling loop
      _closeSwitch->off();
      _openSwitch->on();
      _tick = -1;
    }
  }
  else  // closing...
  {
    if( (_tick == _tickPuffStart) && _puffValve ){
        _puffValve->on();
    }
    if( (_tick == _tickPuffStop) && _puffValve) {
        _puffValve->off();
    }
    if (_tick == _tickAction) { 
      _openSwitch->off();
      _closeSwitch->on();
      _tick = -1;
    }
  }
}

void
BeanDrop::pollStepPneumatic(){

  if (_opening()) {
    if(_tick == _tickOpen) {  // sync to polling loop
      _openValve->on();
      initAST(Open);
      _tick = -1;
    }
  }
  else  // closing...
  {
    if( (_tick == _tickPuffStart) && _puffValve ){
        _puffValve->on();
    }
    if( (_tick == _tickPuffStop) && _puffValve) {
        _puffValve->off();
    }
    if (_tick == _tickAction) { 
      _openValve->off();
      initAST(Closed);
      _tick = -1;
    }
  }
}

   
void
BeanDrop::pollStepV3(){
      
  if(_tick == _tickStart) {
      _enable->off();
  }
  if (_closing()) {
    if( (_tick == _tickPuffStart) && _puffValve ){
        _puffValve->on();
    }
    if( (_tick == _tickPuffStop) && _puffValve) {
        _puffValve->off();
    }
  }
  if (_tick == _tickAction) {  
    if(_opening()){
      _openSwitch->on();
    }else{
      _openSwitch->off();
    }
    _enable->on();
  }
  if (_tick == _tickEnd) {  
    _enable->off();
    _tick = -1;
  }
}


BeanGate::Status
BeanDrop::status(){
  BeanGate::Status status;

  switch (_type){
    case V6_TEMPERATURE_SENSOR_R:
    case V7_PYRA_EVT:

      float currentCoolTemp;

      //use TC as sensor while exiting and TC functional, otherwise use close-sensor
      if (  (_coolTick >= _openTick) 
        &&  (_coolTick <= _closeTick)
        &&  (TempSensor::SUCCESS == _coolerTemp->getFValue(currentCoolTemp))
        &&  ( Constants::BeanDropHotBeansMinS(Config::id()) < _actualRoastDuration )
        ){

        bool coolerEmpty = (currentCoolTemp <= Units::degFtoC(Constants::beanCoolerFullTempF(Config::id())));
        status = (coolerEmpty ? BeanGate::Closed : BeanGate::Open);
      } else
      {
        if(V6_TEMPERATURE_SENSOR_R == _type)
        {
          // All other times, use only the close sensor.
          status = this->_isClosed->logic() ? BeanGate::Open : BeanGate::Closed;
        }else
        {
          status = _openState ? BeanGate::Open : BeanGate::Closed;
        }

      }
      break;

    case V8_SR1_MAIN_BOARD_STEPPER:
      status = _beanSlideStepperGate->opening() ? BeanGate::Open : BeanGate::Closed;
      break;
      
    default:
      status = this->_opening() ? BeanGate::Open : BeanGate::Closed;
      break;
  }
  return status;
}

//---------------------------------------------
//run AST
//AST events doesn't gets enabled until after POST

void BeanDrop::runAST( )
{
  uint32_t nowTime;

  nowTime = DelayTimer::time();
  if ( _bistRunning              ||
      (_desiredState == Unknown) ||
      ((nowTime - _actionStartTime ) < _actionMaxTime) ||
      ( (_type == V6_TEMPERATURE_SENSOR_R) 
        && (_coolTick > _openTick) 
        && (_coolTick <= _closeTick) 
        && ( Constants::BeanDropHotBeansMinS(Config::id()) < _actualRoastDuration )
      ) //block AST during dropping and the roast was long enough to make hot beans
     )
  {
    return;
  }

  bool stuckClosed  = ( _desiredState == Open )    && ( status() != Open );
  bool stuckOpen    = ( _desiredState == Closed )  && ( status() != Closed );
  g_sysMon->event( MsgType::AST, EventID::BeanDropOpen, stuckOpen,    status() );
  g_sysMon->event( MsgType::AST, EventID::BeanDropClosed, stuckClosed,  status() );

}

//---------------------------------------------
//Start a selftest open/close action.
//This function gets called periodically and it needs to complete before timeout.

BeanGate::SelfTestStatus BeanDrop::runBIST( Status stCmd, char *msgBuffer, int bufferLen )
{
  uint32_t nowTime = DelayTimer::time();
  SelfTestStatus testStatus = SelfTestPending;
  COMMAND command = (stCmd == Open) ? BeanDrop::OPEN : BeanDrop::CLOSE;
  BeanGate::Status expectedStatus = (command == OPEN) ? BeanGate::Open : BeanGate::Closed;
  BeanGate::Status startingStatus = (command == OPEN) ? BeanGate::Closed : BeanGate::Open;
  BeanGate::Status actualStatus = status();

  //Start open/close action if it is not already started
  if( not _bistRunning )
  {

    if( actualStatus != startingStatus )
    {
      snprintf(msgBuffer, bufferLen, "Bad state.Cmd=%u st=%u", command, actualStatus);
      testStatus = ErrorState;
    }
    else
    {
      _bistRunning = true;

      g_sysMon->printf(MsgType::BIST, "BeanDrop test: %s\r", (command == OPEN) ? "Open" : "Close" );

      //Start the action, _actionStartTime will be set in exec()
      execOK(command);
      testStatus = SelfTestPending;
    }
    return testStatus;
  }

  if( actualStatus == expectedStatus )
  {
    testStatus = Success;
    snprintf(msgBuffer, bufferLen , "BeanDrop state=%u", expectedStatus );
  }
  else if ( (nowTime - _actionStartTime ) > _actionMaxTime )
  {
    snprintf(msgBuffer, bufferLen , "%s Failed.[%u %u]",
                              (command == OPEN) ? "Open" : "Close", expectedStatus, actualStatus);
    testStatus = (command == OPEN) ? ErrorOpen : ErrorClose;
  }

  if( testStatus != SelfTestPending)
  {
    _bistRunning = false;
  }

  return testStatus;

}
