// ---------------------------------------------------------------------------
// systemMonitor.cpp
//    
// Description: System Monitor & Policy
//
//  Copyright 2020 Bellwether Coffee
//  Author:   Bill Fox
//  
// Created: 27-July-2020
// ---------------------------------------------------------------------------
#include "systemMonitor.h"
#include "kiosk.h"


/* extern Kiosk object to get state  */
extern Kiosk * kiosk;

SystemMonitor::SystemMonitor( Log * log, NvStore * nvStore, SelfTest *selfTest) :
  AlarmCache(nvStore),
  Messenger::Messenger(log),
  _st(selfTest)
{};
//----------------------------------------------------
//- Set the event w/o committing to nvstore if the status of the current event is
//  different than the last one. This will create an Alert-message
//- If this event has reached the fail-threshold commit it to nvstore.
//  This will create a Fail-message
//TODO: We need to discuss the Pass-events strategy.
//      Do we clear the counts if we reach the pass threshold?
//      Do we clear the nvstore bit? ....
//TODO: Since we set the event bit in both alert and failed case,
//      GAC cli command can not distinguish between an alert- and fail- event.
void
SystemMonitor::event( 
    MsgType const msgType,
    EventID const id,
    bool const fail,
    float const data
  )
{
  
  if(not gateEvent(id))
  {
    /* if event is not gated then we proceed with event logic */
    bool failCopy = fail;

    if( not
        (
            MsgType::AST   == msgType
          || MsgType::BIST  == msgType
          || MsgType::POST1 == msgType
          || MsgType::POST2 == msgType
          || MsgType::POST3 == msgType
          || MsgType::TEST  == msgType
        )
      )
    {
      return;
    }

    if( failCopy && isEventUnused(id) )
    {
      return;
    }

    if( not failCopy && _ignorePasses[int(id)] )
    {
      return;
    }

    if( this->msgTypeEnable( msgType ) ){

      bool      nvsFail; // State of this event in nvStore
      IdStatus  status = failCopy ? IdStatus::Fail : IdStatus::Pass;
      bool      queueMessage = false;


      this->readAlarmBit( id, nvsFail );

      // Take action required for a freshly failing event
      if( !nvsFail && failCopy && this->ccExists(id) ){
        status = IdStatus::Alert;
      }

      //update changeCounters and return what the alarm status
      // should be based on the changeCounters. ignore change 
      // counters if this is a test (passes are being ingnored)
      // and go straight to the requested state.
      if(this->ccExists(id) && not _ignorePasses[int(id)] ){
        failCopy = ccIncrementAndTest(id, failCopy, nvsFail);    
      }
      
      if(not failCopy){

        // Only clear alarms if they are not persistent and (AST or POST1),
        if( nvsFail
            && (
              ( not this->isEventCritical( id, EventSeverity::CriticalPersistent )
                && (MsgType::AST == msgType)
              )
              || (MsgType::POST1 == msgType)
              || (MsgType::TEST == msgType)
            )
          ){
          // Update the state in nvStore. Do not commit
          this->writeAlarmBit( id, failCopy, isEventCritical( id, EventSeverity::CriticalPersistent ) );
          queueMessage = true;
        }
      }

      if( this->alwaysQueue( msgType )){
        // Always output a message from POST or BIST, want to see pass!
        queueMessage = true;
      }

      //update changedState based on changeCounter output
      bool eventChangedState = failCopy != nvsFail;

      //For BIST, POST1/2/3 don't check CC. Trigger the event on the first encounter.
      if( 
          (MsgType::AST != msgType)
          || (MsgType::TEST == msgType)
          || (eventChangedState)
        )
      {
        if( failCopy ){
          // This is now a fail, so update it from Alert set above
          status = IdStatus::Fail;
          //If we have reached the event's threshold, commit the event to nvstore only if it is critical Persistent
          this->writeAlarmBit( id, failCopy, this->isEventCritical( id, EventSeverity::CriticalPersistent ) );
          queueMessage = true;
        }
      }

      if( queueMessage ){
        SysMessage sysMsg;
        sysMsg.type   = msgType;
        sysMsg.id     = id;
        sysMsg.status = status;
        sysMsg.data   = data;

        // Queue to App and putty log
        this->queue( MsgQueue::AppOut, sysMsg );

        this->queue( MsgQueue::LogOut, sysMsg );

        // If we are pusblishing a failure, then possibly take action
        if( failCopy ){
          // Take action based on the new status
          if( IdStatus::Alert == status ){
            // Take the alert action
            this->_alertDispatch( sysMsg );
          }
          if( IdStatus::Fail == status ){
            // Take action for a failed event
            this->_failedDispatch( sysMsg );
          }
        }
        else if ( IdStatus::Pass == status ){
            // Take action for a pass event
            this->_passedDispatch( sysMsg );
        }
      }
    }
  }
}

//----------------------------------------------
//Clear a given event
void SystemMonitor::clearEvent( EventID const id )
{
  if ( isEventFailDetected (id, EventSeverity::AllMask ) )
  {
    _ignorePasses[int(id)] = false;
    _st->clearSelfTestError(id);
    //Use Post1 ( or any except AST) to be able to clear events no matter what state
    event(MsgType::POST1, id, SysMonResult::Pass, 0);
  }
}


//----------------------------------------------
// Clear all events using event()
void SystemMonitor::clearAllEvents( )
{
  _st->clearAllSelfTestErrors();
  for(int eventInt =0;  eventInt < int(EventID::NumEvents); eventInt++ )
  {
    //Use Post1 ( or any except AST) to be able to clear events no matter what state
    _ignorePasses[eventInt] = {false};
    event(MsgType::POST1, EventID(eventInt), SysMonResult::Pass, 0);
  }
}

//Clear a given event unconditionally
void SystemMonitor::clearEventUnconditional( EventID const id )
{
  _ignorePasses[int(id)] = false;
  _st->clearSelfTestError(id);

  // write directly to the cache and on through to NvStore
  this->writeAlarmBit( id, false, true  );
}

//----------------------------------------------
// Clear all events unconditionally, use clearEventUnconditional
void SystemMonitor::clearAllEventsUnconditional()
{
  for(int eventInt = 0; eventInt < int(EventID::NumEvents); eventInt++ )
  {
    clearEventUnconditional( EventID(eventInt) );
  }

}




//----------------------------------------------
//Check to see if failed bit is set
bool SystemMonitor::isEventFailDetected( EventID const id, EventSeverity const severity )
{
  bool nvsFail;

  this->readAlarmBit( id, nvsFail );
  return nvsFail && isEventCritical(EventID(id), severity);
}

//----------------------------------------------
//Check to see if specified critical roaster's parts are failed
bool SystemMonitor::isRoasterInCriticalFailure( EventSeverity const severity, bool const log )
{
  bool retVal = false;

  for(int event =0;  event < int(EventID::NumEvents); event++ )
  {
    if( isEventFailDetected(EventID(event), severity) )
    {
      retVal = true;
      if( log )
      {
        g_sysMon->printf("Alarm:%s\r", getFailEventMsg(EventID(event)));
      }
    }
  }

  return retVal;
}


//----------------------------------------------
void SystemMonitor::getAlarmConditions(uint32_t eventArray[], int const maxEventIndex,  EventSeverity const severity )
{
  for( int i = 0; i < maxEventIndex ; i++ )
  {
    eventArray[i] = 0;
  }

  for(int event =0; event < int(EventID::NumEvents); event++ )
  {
    int bit = event;
    int alarmIndex     = (bit / 32);
    uint32_t  bitMask = 1 << (bit % 32);

    if( isEventFailDetected(EventID(event), severity) )
    {
      eventArray[alarmIndex] |= bitMask;
    }
  }
}


// Local functions
void
SystemMonitor::_alertDispatch( SysMessage const &msg ){

  switch( msg.id ){
    case EventID::BypassTC:
    default:
      break;
  }
};

  
void
SystemMonitor::_failedDispatch( SysMessage const &msg ){

  switch( msg.id ){

    case EventID::InletTC:
    case EventID::BeanFrTC:
    case EventID::HtrOutTC:
    case EventID::BypassTC:
    case EventID::DrumBtmTC:
    case EventID::ChaffCan:
    case EventID::BeanFrontProbePreheat:
    case EventID::DrumEmpty:
    case EventID::InterlockMainHeater:     
    case EventID::InterlockAuxHeater:        
    case EventID::InterlockDrum: 
    case EventID::MainBlowerCrit:
    case EventID::BeanFrontProbeProfile:
      setEvent( ActionEvents::ExpelBeans );
      break;

    case EventID::Bypass:
    case EventID::BypassStuck:
      // do not initialize the bypass for now
      // setEvent( ActionEvents::BypassInit );
      break;
    case EventID::DrumAgCritical:
    case EventID::DrumAgMotorStall:
    case EventID::PreheatTimeout:
    case EventID::PreheatTimeoutMax:
    case EventID::PreheatOverheat:
    case EventID::HeaterShortedCrit:
      setEvent( ActionEvents::ShutdownDrum );
      break;

    case EventID::DrumAgNonCrit:
    case EventID::BypassLevel2:
    case EventID::HeaterStuckOpenCrit:
      setEvent( ActionEvents::SoftShutdownDrum);
      break;
    case EventID::ExhaustBlowerCrit:
      setEvent( ActionEvents::BeanCoolerShutdown);
      break;

    case EventID::ExhaustBlowerOneRuntime:
      {
        NvStore::NvReg reg = NvStore::Int_ExhaustBlowerOneChipFreeze;
        int32_t errCount {0};
        g_nvStore->read( reg , errCount);
        errCount++;
        g_sysMon->printf( "lifetime runtime errors %d\r", errCount);
        g_nvStore->write( reg , errCount, true);
      }
      break;

    case EventID::ExhaustBlowerTwoRuntime:
      {
        NvStore::NvReg reg = NvStore::Int_ExhaustBlowerTwoChipFreeze;
        int32_t errCount {0};
        g_nvStore->read( reg , errCount);
        errCount++;
        g_sysMon->printf( "lifetime runtime errors %d\r", errCount);
        g_nvStore->write( reg , errCount, true);
      }
      break;

    case EventID::CoolerEmpty:
    case EventID::BeanDropClosed:
    case EventID::BeanExit:
    case EventID::BeanCoolingRiseTimeout:
      setEvent( ActionEvents::CoolInDrumDuringCool );
      break;
    case EventID::MainBlowerRuntime:
      {
        NvStore::NvReg reg = NvStore::Int_MainBlowerChipFreeze;
        int32_t errCount {0};
        g_nvStore->read( reg , errCount);
        errCount++;
        g_sysMon->printf( "lifetime runtime errors %d\r", errCount);
        g_nvStore->write( reg , errCount, true);
      }
      setEvent( ActionEvents::ShutdownHeaterInterlock );
      break;
    case EventID::InterlockBlower:        
      setEvent( ActionEvents::ResetMainBlower );
      break;
    default:
      break;
  }
};

void
SystemMonitor::_passedDispatch( SysMessage const &msg ){
  switch( msg.id ){
    case EventID::MainBlowerRuntime:
      setEvent( ActionEvents::RemoveHeaterInterlockBlock );
      break;
    default:
      break;
  }
};


bool SystemMonitor::gateEvent(const EventID event)
{

  bool gated = true;
  /* get current state machine state */
  Kiosk::E_States state = static_cast<Kiosk::E_States>(kiosk->getState());

  
  if( (state < Kiosk::E_States::ST_MAX_STATES) 
      && (event < EventID::NumEvents) )
  {
    uint32_t stateMask = 1 << state;
    uint32_t eventStateMask = getEventMask(event);

    if( (eventStateMask & stateMask) == stateMask)
    {
      /* event not gated */
      gated = false;
    }
  }
  else
  {
    /* if state or event non-existent gate action by default */
  }

  return gated;
}

