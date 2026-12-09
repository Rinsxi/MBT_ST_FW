// ---------------------------------------------------------------------------
// kioskState.cpp
//    
// Created: 9/27/2016
// ---------------------------------------------------------------------------

/* Includes ------------------------------------------------------------------*/
#include <assert.h>
#include "StateMachineEvent.h"
#include "kiosk.h"
#include "systemMonitor.h"

#define SUBSTATE_HSM_LOG

// togglable logging for internal state machine behaviors
#ifdef SUBSTATE_HSM_LOG
#define HSM_LOG(...) g_sysMon->printf(__VA_ARGS__); g_sysMon->printf("\r")
#else
#define HSM_LOG(...) //empty line 
#endif


/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/

/* Public functions ----------------------------------------------------------*/

void Kiosk::state(const E_States req)
{
  switch (req) {
  case ST_RESET:
    // //this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_RESET);
    break;
  case ST_INITIALIZE:
    // MainEventManager.emitEvent(EventManager::Event::TRANSITION_INIT);
    Initialize_Event();
    break;
  case ST_OFFLINE:
    // MainEventManager.emitEvent(EventManager::Event::TRANSITION_OFFLINE);
    Offline_Event();
    break;
  case ST_READY:
    // MainEventManager.emitEvent(EventManager::Event::TRANSITION_READY);
    Ready_Event();
    break;
  case ST_PREHEAT:
    // MainEventManager.emitEvent(EventManager::Event::TRANSITION_PREHEAT);
    Preheat_Event();
    break;
  case ST_ROAST:
    // MainEventManager.emitEvent(EventManager::Event::TRANSITION_ROAST);
    Roast_Event();
    break;
  case ST_COOL:
    // MainEventManager.emitEvent(EventManager::Event::TRANSITION_COOL);
    Cool_Event();
    break;
  case ST_SHUTDOWN:
    // MainEventManager.emitEvent(EventManager::Event::TRANSITION_SHUTDOWN);
    Shutdown_Event();
    break;
  case ST_ERROR:
    // MainEventManager.emitEvent(EventManager::Event::TRANSITION_ERROR);
    Error_Event();
    break;
  case ST_STANDBY:
    // MainEventManager.emitEvent(EventManager::Event::TRANSITION_STANDBY);
    Standby_Event();
    break;
  case ST_PURGE:
    Purge_Event();
    break;
  case ST_PREHEAT_WHILE_COOLING:
    //not yet implemented
    break;
  default:
    assert(0);
    break;
  }
}

void Kiosk::Standby_Event()
{
  HSM_LOG("calling Standby_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_STANDBY);
}

void Kiosk::Initialize_Event()
{
  HSM_LOG("calling Initialize_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_INIT);
}

void Kiosk::Offline_Event()
{
  HSM_LOG("calling Offline_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_OFFLINE);
}

void Kiosk::Ready_Event()
{
  HSM_LOG("calling Ready_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_READY);
}

void Kiosk::Preheat_Event()
{
  HSM_LOG("calling Preheat_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_PREHEAT);
}

void Kiosk::Roast_Event()
{
  HSM_LOG("calling Roast_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_ROAST);
}

void Kiosk::Cool_Event()
{
  HSM_LOG("calling Cool_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_COOL);
}

void Kiosk::Shutdown_Event()
{
  HSM_LOG("calling Shutdown_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_SHUTDOWN);
}

void Kiosk::Error_Event()
{
  HSM_LOG("calling Error_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_ERROR);
}

void Kiosk::Purge_Event()
{
  HSM_LOG("calling Purge_Event \r");
  this->MainEventManager.emitEvent(EventManager::Event::TRANSITION_PURGE);
}
