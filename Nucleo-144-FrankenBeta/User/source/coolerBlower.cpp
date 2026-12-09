
// ---------------------------------------------------------------------------
// coolerBlower.cpp
//
// Description: Cooler blower controller
//
// Created: 2020-12-15
// ---------------------------------------------------------------------------




#include "coolerBlower.h"
#include "motor.h"
#include "options.h"
#include "systemMonitor.h"
#include "units.h"
#include "stmGpio.h"


/*
 * CoolerBlower constructor
 */
CoolerBlower::CoolerBlower( MCT8329a_BldcDriver * coolerMotorDriver, MCT8329a_BldcDriver * secondCoolerMotorDriver  ) :
  _coolerDriver(coolerMotorDriver),
  _coolerDriverTwo(secondCoolerMotorDriver),
  Tachometer( Tachometer::CoolerBlower, nullptr )
{
};


CoolerBlower::CoolerBlower( 
    HwPwm* hwPwm, 
    HwPwm* hwPwmAlt, 
    TIM_HandleTypeDef * const counterHandle,
    HighVoltage * const highVoltage,
    Opto * powerDisabled,
    bool inverted):
   _hwPwm(hwPwm),
   _hwPwmAlt(hwPwmAlt),
   MinPwm(computeMinPwm()),
   _pwm(MinPwm),
   _highVoltage(highVoltage),
   _powerDisabled(powerDisabled),
   _inverted(inverted),
   Tachometer( Tachometer::CoolerBlower, counterHandle )
{
   if( hwPwm == NULL && hwPwmAlt == NULL ){
      g_sysMon->printf("%s Error. Must have one hwPwm non-null\r",name() );
   }
}

int CoolerBlower::getFastPwm()
{
  /* PWM-drive exhaust ignores the stored fast speed so ExstPct is 600,
     and the cool dither of +25 makes the other step 625. */
  if( g_options
      && g_options->includes( Options::EnablePWMdriverForExhaustBlower ) )
  {
    return Constants::COOLER_BLOWER_PWM_DRIVE_FAST_PWM(Config::id());
  }

  int32_t coolerBlowerFast = 0;
  g_nvStore->read( NvStore::Int_FastCoolerBlowerSpeed, coolerBlowerFast );
  return
      coolerBlowerFast == 0
      ? Constants::COOLER_BLOWER_FAST_PWM(Config::id())
      : coolerBlowerFast
      ;
}

/**
 * Set PWM duty cycle using _hwpwm
 * Speed is actually duty-cycle * 10
 *
 */
Motor::Status CoolerBlower::setSpeed(int speed)
{

   updateMotor( float(Units::bound(speed, 0, 1000)) );
   _stateTick = 0;

   // This is required to let State() know speed has been changed
   _state = speed > 0 ? Motor::On : Motor::Off;

   return Success;
}

/**
 * Setting the CoolerBlower state using _hwpwm
 *
 */
Motor::Status CoolerBlower::setState(State state, const int speed)
{

   Status retStatus = Success;
   float dutyCyclePct = 0.0;

   if (state == _state){
      return retStatus;
   }
   else{
      _stateTick = 0;
   }

   switch(state){
      case Fast:
         dutyCyclePct = (float) this->getFastPwm();
         break;

      case FlowReversal:
         dutyCyclePct = (float) this->getFlowReversalCompPwm(); 
         break;

      case Slow:
         dutyCyclePct = (float) Constants::COOLER_BLOWER_SLOW_PWM(Config::id());
         break;

      case Idle:
         dutyCyclePct = (float) Constants::COOLER_BLOWER_IDLE_PWM(Config::id());
         break;

      case Off:
         dutyCyclePct = (float) Constants::COOLER_BLOWER_OFF_PWM(Config::id());
         break;

      default:
         //If state is not supported, turn pwm off.
         dutyCyclePct = (float) Constants::COOLER_BLOWER_OFF_PWM(Config::id());
         g_sysMon->printf("%s, state=%d not supported\r", __PRETTY_FUNCTION__, state);
         retStatus = WrongState;
         state = Off;
         break;
   }

   _state = state;

   if ( _doLog )
   {
     // This is only necessary when the duty cycle is servo'd
     if( (_hwPwm != nullptr) && (_hwPwm->getTarget() != dutyCyclePct) )
     {
       g_sysMon->printf("Cooler Blower -> %4.0f\r", dutyCyclePct / 10.0);
     }

     // This is only necessary when the duty cycle is servo'd
     if( (_hwPwmAlt != nullptr) && (_hwPwmAlt->getTarget() != dutyCyclePct) )
     {
       g_sysMon->printf("Cooler Blower Alt-> %4.0f\r", dutyCyclePct / 10.0);
     }
   }

   updateMotor( dutyCyclePct );

   return retStatus;
}

void
CoolerBlower::updateMotor( float const target )
{

  // highjacking the function and passing the target command as a 
  // speed percent value to the bodine motor object
  if( _coolerDriver ){
    _coolerDriver->setSpeed( uint32_t(target) );
    if ( _coolerDriverTwo ){
      _coolerDriverTwo->setSpeed( uint32_t(target) );
    }
    _target = _speed = int(target);
  }
  else {
    // Update and let pollTask change the _target
    // 0 (stopped) is the only target allowed below MinPwm
    _target = (target <= 0.0) ? 0.0 : Units::max( target, MinPwm );
  }

}

void
CoolerBlower::pollTask()
{
  // Is contactor off?
  // Disable this behavior in Pyra per Rin
  // if( not Config::pyraHW() && _powerDisabled->logic()){ 
  //   setState(Motor::Off); 
  //   _target = 0;
  // }

  // Must gently accelerate the PWM driven cuz one broke
  if( _target > _pwm
      && (_hwPwm || _hwPwmAlt)  // Only for the pwm driven motors
    )
  {
    // gently accelerate the motor
    _pwm += 100.0;
    if( _pwm > _target )
    {
      _pwm = _target;
    }
  }
  else // No need to contrl deceleration
  {
    _pwm = _target;
  }

  // update the new speed for Motor::
  _speed = int(_pwm);

  // Update the hardware PWM(s)
  if( _hwPwm )
  {
    _hwPwm->setDutyCycle(_pwm);
  }
  if( _hwPwmAlt )
  {
    _hwPwmAlt->setDutyCycle(_pwm);
  }

  // Tachometer poll task
  // tachPollTask();

  runAST();

  _stateTick++;
}

void 
CoolerBlower::runAST()
{
  // g_sysMon->event( MsgType::AST, EventID::ExhaustBlower, !isMotorHealthy(), 0);
}


