// --------------------------------------------------------------------------
//  power.cpp
//
//  Description: Power management, safety monitor
//
//  Bill Fox, 21 January 2021
//
// --------------------------------------------------------------------------

#include "highVoltage.h"
#include "systemMonitor.h"
#include "config.h"

HighVoltage::HighVoltage( Type const type, 
    Interlock *interlock,
    Opto *active,
    DigitalOutput *holdFFd,
    DigitalOutput *momentaryClk,
    Opto  *momentaryIn
    )
  :
  _type(type),
  _interlock(interlock),
  _active(active),
  _momentaryClk(momentaryClk),
  _momentaryIn(momentaryIn),
  _holdFFd(holdFFd),
  _activeResult(false),
  _activePrevious(false),
  _activeCount(0),
  _sequenceCounter(-1),
  _lastState(Standby)
{ };

HighVoltage::HighVoltage( Type const type, Interlock *interlock, Opto *active, DigitalOutput *holdFFd ) :
  HighVoltage( type, interlock, active, holdFFd, nullptr, nullptr ){};

HighVoltage::HighVoltage( Type const type, Interlock *interlock, Opto *active ) :
  HighVoltage( type, interlock, active, nullptr, nullptr, nullptr ){};

HighVoltage::HighVoltage( Type const type ) :
  HighVoltage( type, nullptr, nullptr, nullptr, nullptr, nullptr ){};

void
HighVoltage::state( State const newState ){

  if( NoControl != _type && newState != this->state() ){
    g_sysMon->printf("_interlock->safe() = %d\r", _interlock->safe() );
    if( MotorPower == newState ){
      motorPower(true);
      g_sysMon->printf("Motor Power set to ON\r");
    }else if( MotorPowerPossible == newState && AIO == _type ){
      motorPower(true);
      g_sysMon->printf("Motor Power Possible\r");
    }else if( Standby == newState ){
      motorPower(false);
      g_sysMon->printf("Motor Power set to OFF\r");
    }
    //g_sysMon->printf("Hig hVoltage set to %s\r", stateStr(newState) );
  }
}

HighVoltage::State
HighVoltage::state(){
  State state {Standby};

  switch( _type ){

    case NoControl:
      state = MotorPower; // This case is alway motor power if we have any power
      break;

    case AIO:
      state = (_activeResult && isActive())  ? MotorPower :
        (isActive() ? MotorPowerPossible : Standby);
      break;

    case ControlBoard:
    case ControlBoardRevDBplus:
    default:
      state =  isActive() ? MotorPower : Standby;
      break;
  }

  return state;
}

void
HighVoltage::motorPower( bool const on ){
  switch( _type ){

    default:
    case NoControl:
      break;

    case AIO:          // Minimal control start at A I/O rev E, only MotorPower -> Standby
      break;

    case ControlBoard: // Control board can control Standby <-> MotorPower transitions
    case ControlBoardRevDBplus:
      // remove enabling heater power since we do that when we enter preheat/roast
      //heaterPowerEnable(on);
      break;
  };
};

bool HighVoltage::heaterPowerEnable(bool const on)
{
  bool retVal = false;

  _goToOn = on;
  g_sysMon->printf("HighVoltage: heaterPowerEnable( %s ) command received\r", _goToOn ? "ON": "OFF" );

  switch(_type){

    default:
      g_sysMon->printf("HighVoltage: type not supported\r");
      break;

    case ControlBoardRevDBplus:
    case SR1_MainBoard:
      if( not
          (
            _goToOn
            && _interlock->safe() // futile to turn on if not safe
          )
        )
      {
        _goToOn = false;
      }

      // Let the sequencer (state machine) control the _holdFFd & _momentaryClk
      _sequenceCounter = SequenceStart;

      break;
  }

  if( (on == _goToOn)
      && (_sequenceCounter == SequenceStart) )
  {
    /*
      request is succesful if sequence is started and is the correct request,
      this does not indicate heater is actually on yet
    */
    retVal = true;
  }

  return retVal;
}

bool HighVoltage::heaterRelayStatus(){
  if( _momentaryIn )
  {
    /* Relay Status can only SET if both IL_FUTURE and RELAY_COIL_IN are true, this validates the Relay Status ONLY */
    return 
      ( Config::sr1MainBdC1plus() ? _momentaryIn->logic() : not _momentaryIn->logic() )
      && _interlock->safe();
  }
  else
  {
    return false;
  }
}

bool HighVoltage::isInterlockBroken(void)
{
  return _interlock->isBroken();
}


bool HighVoltage::performingStateChangeSequence(void)
{
  bool retVal = false;

  if(_sequenceCounter > 0)
  {
    retVal = true;
  }

  return retVal;
}

void
HighVoltage::pollTask()
{

  State presentState = state();
  if( presentState != _lastState ){
    g_sysMon->printf("HighVoltage: status change to %s\r", this->stateStr(presentState) );
    _lastState = presentState;
  }

  if( not _interlock->safe() )
  {
    _holdFFd->state(false);
  }

  switch(_type){
    default:
      break;


    case ControlBoardRevDBplus:
    case SR1_MainBoard:
      _activeResult = isActive();

      //      Heater Relay Timing Diagrams
      //
      //                      _____________________
      //  Hold / D        ????/
      //
      //  SequenceCounter | 0 | 1 | 2 | 3 | 0 | 0 |
      //                           ___
      //  Momentary / Clk ????\___/   \____________
      //
      //                           ___
      //  RELAY_ENA       ????\___/   \____________
      //  (No flip flop in use)
      //                            _______________
      //  RLY_Q           _________/
      //  (RLY_Q only meaningful if flip flop in use))
      //
      //*******************************************
      //
      //  Heater Relay Off
      //  Case with RELAY_COIL-_COMPARE asserted
      //  (This means the flip flop is doing the
      //  latching)
      //
      //  Hold / D        ????\____________________
      //
      //  SequenceCounter | 0 | 1 | 2 | 3 | 0 | 0 |
      //                           ___
      //  Momentary / Clk ????\___/   \____________
      //
      //                  _________
      //  RLY_Q/RELAY_ENA          \_______________
      //
      //*******************************************
      //
      //  Heater Relay Off
      //  Case with RELAY_COIL-_COMPARE deasserted
      //  (this means the relay contact is doing the
      //  latching)
      //
      //  Hold / D        ????\____________________
      //
      //  SequenceCounter | 0 | 1 | 2 | 3 | 0 | 0 |
      //
      //  Momentary / Clk ????\____________________
      //
      //
      //  RLY_Q           don't care
      //
      //

      switch(_sequenceCounter){

        case 0:
        {
          // idle
          break;
        }
        case 1:
        {
          if( not _goToOn )
          {
            // Only update early if going off
            _interlock->set_goToOn( _goToOn );
          }
          _momentaryClk->off();       // assure clock is off so we get a rising edge
          _holdFFd->state(_goToOn);   // Set up desired data before rising edge
          break;
        }
        case 2:
        {
          if(
            _goToOn   // always assert momentary / clock when turning on
            || (
                // Only clock when going off when it is possible RLY_Q is on
                not _goToOn
                && ( Config::sr1MainBdC1plus() ? _momentaryIn->logic() : not _momentaryIn->logic() )
              )
            )
          {
            _momentaryClk->on();
          }
          break;
        }
        case 3:
        {
          // Can't update going on until output is stable
          _interlock->set_goToOn( _goToOn );


          // Unconditionally deassert momentary / clock
          _momentaryClk->off();

          // must maintain _holdFFd for the relay matching mode (this is HOLD!)

          // All done
          _sequenceCounter = 0;

          // log what happened, hardware failures can be caught with this
          // as well as showing can't turn on if "unsafe"

          bool relayStatus = heaterRelayStatus();
          
          g_sysMon->printf("Setting heater power to %s %s interlock = %s\r",
              _goToOn ? "ON" : "OFF",
              (relayStatus == _goToOn)  ? "succeeded" : "failed",
              _interlock->safe() ? "safe" : "unsafe"
              );
          
          /* once heater relay has been enabled we can unmute interlock relay coil- */
          if(_goToOn)
          {
            /*
                if we requested to go to ON state unmute, regardless if we succeeded
                this is because if we failed, its likely due to interlock.
             */
            _interlock->unmuteLink(Interlock::InterlockList::RelayCoilNegative);
          }
          else
          {
            /* if we requested the OFF state mute link */
            _interlock->muteLink(Interlock::InterlockList::RelayCoilNegative);
          }
          break;
        }
        default:
        {
          /* should not arrive at this value, simply send to IDLE */
          
          break;
        }

      }

      if( _sequenceCounter > 0 )
      {
        _sequenceCounter++;
      }
  }

  // Release PC5 once at least one full second has elapsed. pollTask()
  // runs every 100ms, so elapsed time keeps the low pulse at >=1s
  // even if preheat was entered just before this tick.
  if( _preheatTriggerPulseActive
      && (DelayTimer::time() - _preheatTriggerPulseStartTime) >= (1000 * DelayTimer::One_msec()) )
  {
    _preheatTrigger->on();
    _preheatTriggerPulseActive = false;
  }
}

void HighVoltage::pulsePreheatTrigger()
{
  _preheatTrigger->off();
  _preheatTriggerPulseStartTime = DelayTimer::time();
  _preheatTriggerPulseActive = true;
}
