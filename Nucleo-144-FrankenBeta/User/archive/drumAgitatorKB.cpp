#include "drumAgitatorKB.h"
#include "systemMonitor.h"
#include "motor.h"

DrumAgitatorKB::DrumAgitatorKB( Constants::DRUM_AGITATOR_CTLS type, HwPwm *hwPwm, Switch* fwd, Switch* rev ) :
  _type(type),
  _hwPwm(hwPwm),
  _switch(rev),
  _switchFwd(fwd),
  _switchRev(rev),
  _pwm(0),
  _seqState(0)
{
  if(Constants::V2_REVERSING_DC_CONTROLLER == _type){
    _v2enable(false);
  }
  
 // setState(DrumAgitator::OFF, 0);  //commented out to avoid logging during inst.
};

DrumAgitatorKB::DrumAgitatorKB( Constants::DRUM_AGITATOR_CTLS type, HwPwm *hwPwm, Switch *swtch ) :
  DrumAgitatorKB::DrumAgitatorKB( type, hwPwm, swtch, NULL ){}

Motor::Status DrumAgitatorKB::setState(State state, const int speed){

  int newSpeed = speed;

  //Can't change things when busy....
  if(0 != _seqState){
    g_sysMon->printf(_logHeader);
    g_sysMon->printf("busy, command ignored\r");
    return Busy;
  }

  if( newSpeed > 1000 ){
    newSpeed = 1000;
  }else if( newSpeed < 0 ){
    newSpeed = 0;
  }

  if( Off == state ){
    newSpeed = 0;
  }

  if ( _doLog ){
    g_sysMon->printf("%s new state %s, new speed %d\r", _logHeader, _stateStr(state), speed);
  }


  if( state == _state ){
    _updatePWM( newSpeed );
  }else{
    _state = state;
    _speed = newSpeed;
    // Start up the sequencer
    _seqState = 1;
  }

  return Success;
}

Motor::Status DrumAgitatorKB::setSpeed(const int speed){
  return setState( _state, speed );
}

Motor::Status DrumAgitatorKB::setDirection( State newState ){
  if( Init != newState ){
    return setState( newState, _speed );
  }
  return WrongState;
}

void DrumAgitatorKB::pollTask(){
  if(0 == _seqState){
    return;
  }
  switch(_type){
    case Constants::V1_SWITCH_IS_REVERSING_RELAY:
      switch(_seqState){
        case 1:
          _hwPwm->setDutyCycle(0.0);
          break;
        case 2:
          Reverse == _state ? _switch->on() : _switch->off();
          break;
        case 3:
          _updatePWM(_speed);
          break;
        default:
          break;
      }
      break;
    case Constants::V2_REVERSING_DC_CONTROLLER:
      switch(_seqState){
        case 1:
          _v2enable(false);
          break;
        case 2:
          _updatePWM(_speed);
          break;
        case 3:
          if((Forward == _state) || (Reverse == _state)){
            _v2enable(true);
          }
          break;
        default:
          break;
      }
      break;
    case Constants::V3_REVERSING_AC_TWO_ENABLES:
      switch(_seqState){
        case 1:
          _hwPwm->setDutyCycle(0.0);
          break;
        case 2:
          if( Forward == _state){
            _v3enable(_switchRev, false);
            _v3enable(_switchFwd, true);
          }else if( Reverse == _state ){
            _v3enable(_switchFwd, false);
            _v3enable(_switchRev, true);
          }else
          {
            _v3enable(_switchFwd, false);
            _v3enable(_switchRev, false);
          }
          break;
        case 3:
          _updatePWM(_speed);
          break;
        default:
          break;
      }
      break;
    default:
      break;
  }
  _seqState++;
  if(3 < _seqState){
    _seqState = 0;
  }
  return;
}

// Private functions

void DrumAgitatorKB::_updatePWM( const int speed ){
  _speed = speed;

  switch(_type){
    case Constants::V1_SWITCH_IS_REVERSING_RELAY:
    case Constants::V3_REVERSING_AC_TWO_ENABLES:
      _pwm = _speed;
      break;
    case Constants::V2_REVERSING_DC_CONTROLLER:
      // 500 is center point, above we go forward, below we go reverse
      {
        int newSpeed = _speed;
        if( newSpeed < 10 ){
          newSpeed = 10;
        }
        if( Forward == _state ){  // Inverted!
          _pwm = 626.0 - float(newSpeed) * 0.626;
        }else{
          _pwm = 626.0 + float(newSpeed) * 0.626;
        }
      }
      break;
    default:
      break;
  }

  if( (Off != _state) && _doLog ){
    g_sysMon->printf("Drum agitator wrote %5.0f to pwm\r", _pwm);
  }

  _hwPwm->setDutyCycle(_pwm);
}


void DrumAgitatorKB::_v2enable(const bool enb){
  if(enb){
    _switch->off(); // Inverted! 
  }else{
    _switch->on();
  }
}

void DrumAgitatorKB::_v3enable(Switch *sw, const bool enb){
  if(enb){
    sw->off();  // Inverted!
  }else{
    sw->on();
  }
}


