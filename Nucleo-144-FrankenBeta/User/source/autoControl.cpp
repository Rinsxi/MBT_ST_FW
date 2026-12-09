#include "autoControl.h"

AutoControl::AutoControl( PID *roast ) :
  _mode(AUTO),
  _roast(roast)
{
  _roast->setAuto(PID::AUTO);
}

void
AutoControl::enterReady(){
  _roast->setAuto(PID::AUTO);
}

void
AutoControl::enterRoast(){
  if(MANUAL_ROAST == _mode){
    _roast->setAuto(PID::MANUAL);
  }else{
    _roast->setAuto(PID::AUTO);
  }
}

void
AutoControl::enterOther(){
      _roast->setAuto(PID::AUTO);
}
