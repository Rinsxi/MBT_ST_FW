#include "kiosk.h"
#include "errorHandler.h"
#include "modbus.h"

void Kiosk::healthCheck()
{
      int  dr;
      bool fresh;

// Monitor #1 -  Main Blower should always be FORWARD 
  fresh = _mainBlower->getDirection( dr);

  if ( fresh && (MainBlower::FORWARD != dr) ) {
      g_sysMon->printf("Sysmon: Unexpected Main Blower Direction, correcting\r");
      if (not Constants::mainBlowerAllowReverse(Config::id())) {   // lab test condition only, no remediation
        _mainBlower->setState(Motor::Forward, false);
      }
  }


  // Monitor #2 - When Main Blower is above 200, the Main Pressure should be > 10 hundreths H2O.
  // Monitor #3 - When Filter Pressure > 100 hundreths H2O, clean filters
}

void
Kiosk::doMonitorActionEvents(){

  for( int i = int(ActionEvents::FirstItem); i < int(ActionEvents::NumItems); i++){
    if( g_sysMon->testAndClearEvent( ActionEvents(i)) ){
      switch( ActionEvents(i) ){

        case ActionEvents::ExpelBeans:
          this->expelBeans();
          break;
        case ActionEvents::BypassInit:
          _bypass->init( Bypass::KioskMonitor );
          break;
        case ActionEvents::ShutdownDrum:
          this->shutdownDrum();
          break;
        case ActionEvents::SoftShutdownDrum:
          this->softShutdownDrum();
          break;
        case ActionEvents::BeanCoolerShutdown:
          this->beanCoolerShutdown();
          break;
        case ActionEvents::CoolInDrumDuringCool:
          this->coolInDrumDuringCool();
          break;
        case ActionEvents::ResetMainBlower:
          g_sysMon->printf("executing ResetMainBlower action event\r");
          this->_mainBlowerStarter->resetDriverChip();
          // reset chip freeze testmode
          this->_testMode &= ~Kiosk::MimicFrozenMainBlowerChip;
          break;
        case ActionEvents::ShutdownHeaterInterlock:
          g_sysMon->printf("executing ShutdownHeaterInterlock action event\r");
          this->_testMode &= ~Kiosk::MimicFrozenMainBlowerChip;
          this->_heater->setHeaterState(Heater::HeaterState::Off);
          switch( this->state() ){
            case Kiosk::ST_ROAST:
              // this->_roastLimiter->setEnable(false);
              break;
            default:
              break;
          }
          break;
        case ActionEvents::RemoveHeaterInterlockBlock:
        {
          // clear InterlockBlower Alarm to allow contacter to turn on
          g_sysMon->event( MsgType::AST, EventID::InterlockBlower, SysMonResult::Pass, 0);
          switch( this->state() ){
            case Kiosk::ST_ROAST:
              // this->_roastLimiter->setEnable(true);
              // no break intentional, ROAST will do both actions
            case Kiosk::ST_PREHEAT:
              this->_heater->setHeaterState(Heater::HeaterState::On);
              break;
            default:
              break;
          }
        }
          break;
        default:
          break;
      }
    }
  }
}



void
Kiosk::expelBeans(){

  g_sysMon->printf("expelBeans(): ");

  switch( this->state() ){

    case Kiosk::ST_PREHEAT:
      phDone();
      Shutdown_Event();
      g_sysMon->printf("executed Shutdown_Event()");
      break;
    case Kiosk::ST_ROAST:
      _temperatureControlOff();
      // Cool_Event();
      this->MainEventManager.emitEvent(EventManager::Event::WAITING_FOR_COOLING_TRAY);
      g_sysMon->printf("executed Cool_Event()");
      break;
    default:
      g_sysMon->printf("no action required()");
      break;
  }
  g_sysMon->printf("\r");
}

void
Kiosk::shutdownDrum(){

  g_sysMon->printf("shutdownDrum(): ");

  switch( this->state() ){

    case Kiosk::ST_PREHEAT:
      phDone();
      Shutdown_Event();
      g_sysMon->printf("executed Shutdown_Event()");
      break;
    case Kiosk::ST_ROAST:
      _temperatureControlOff();
      // Cool_Event();
      this->MainEventManager.emitEvent(EventManager::Event::WAITING_FOR_COOLING_TRAY);
      requestCoolBeansInDrum();
      g_sysMon->printf("executed Cool_Event() with limited cooling beans in drum");
      break;
    default:
      g_sysMon->printf("no action required()");
      break;
  }
  g_sysMon->printf("\r");
}

void
Kiosk::softShutdownDrum(){

  g_sysMon->printf("softShutdownDrum(): ");

  switch( this->state() ){

    case Kiosk::ST_PREHEAT:
      phDone();
      Shutdown_Event();
      g_sysMon->printf("executed Shutdown_Event()");
      break;
    default:
      g_sysMon->printf("no action required()");
      break;
  }
  g_sysMon->printf("\r");
}
void
Kiosk::beanCoolerShutdown(){

  g_sysMon->printf("beanCoolerShutdown(): ");

  switch( this->state() ){

    case Kiosk::ST_PREHEAT:
      phDone();
      Shutdown_Event();
      g_sysMon->printf("executed Shutdown_Event()");
      break;
    case Kiosk::ST_ROAST:
      _temperatureControlOff();
      // Cool_Event();
      this->MainEventManager.emitEvent(EventManager::Event::WAITING_FOR_COOLING_TRAY);
      requestCoolBeansInDrum();
      g_sysMon->printf("executed Cool_Event() and cooling beans in drum");
      break;
    case Kiosk::ST_COOL:
      _beansStayInCooler = true; // delay exiting until safe to do so
      g_sysMon->printf("keeping beans in cooler");
      break;
    default:
      g_sysMon->printf("no action required()");
      break;
  }
  g_sysMon->printf("\r");


}
void
Kiosk::coolInDrumDuringCool(){
  g_sysMon->printf("coolInDrumDuringCool(): ");

  switch( this->state() ){


    case Kiosk::ST_PREHEAT:
      phDone();
      Shutdown_Event();
      g_sysMon->printf("executed Shutdown_Event()");
      break;
    case Kiosk::ST_ROAST:
      _temperatureControlOff();
      this->MainEventManager.emitEvent(EventManager::Event::WAITING_FOR_COOLING_TRAY);
      // Cool_Event();
      requestCoolBeansInDrum();
      g_sysMon->printf("executed Cool_Event() with limited cooling beans in drum");
      break;
    case Kiosk::ST_COOL:
    {
      // should never be executed after the bean drop closes
      if (_coolTickUpS > Constants::BeanDropCloseTimeUpS(Config::id()) + 1){
        g_sysMon->printf("no action required()");   
      }
      else{
        // Already in cool State, no need to call Cool_Event();
        requestCoolBeansInDrum();

        g_sysMon->printf("cooling beans in drum");
      }
      break;
    }
    default:
      g_sysMon->printf("no action required()");
      break;
  }
  g_sysMon->printf("\r");

}
// eof
