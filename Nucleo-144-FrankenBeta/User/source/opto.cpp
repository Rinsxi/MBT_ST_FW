// ---------------------------------------------------------------------------
// opto.cpp
//    
// Created: 9/2/2015
// ---------------------------------------------------------------------------

#include "opto.h"
#include "hardwareDefines.h"
#include "errorHandler.h"
#include "constants.h"
extern ErrorHandler* g_errorHandler;

Opto::Opto(Name const name, PCF8575 *const ioExpander)
  : DigitalInput( ioExpander ),
    _name(name)
{
  _currentTrigger = NONE;
  _gpioPort = {nullptr};
  _pullupType = PULL_UP; // pcf8575 is always pull up
  _isInterruptCapable = false;
  switch(name) {
    case OPTO_100:
      this->_device   = DIGITAL_INPUT_100_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_100_PIN();
      break;
    case OPTO_101:
      this->_device   = DIGITAL_INPUT_101_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_101_PIN();
      break;
    case OPTO_102:
      this->_device   = DIGITAL_INPUT_102_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_102_PIN();
      break;
    case OPTO_103:
      this->_device   = DIGITAL_INPUT_103_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_103_PIN();
      break;
    case OPTO_104:
      this->_device   = DIGITAL_INPUT_104_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_104_PIN();
      break;
    case OPTO_105:
      this->_device   = DIGITAL_INPUT_105_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_105_PIN();
      break;
    case OPTO_106:
      this->_device   = DIGITAL_INPUT_106_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_106_PIN();
      break;
    case OPTO_107:
      this->_device   = DIGITAL_INPUT_107_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_107_PIN();
      break;
    case OPTO_108:
      this->_device   = DIGITAL_INPUT_108_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_108_PIN();
      break;
    case OPTO_109:
      this->_device   = DIGITAL_INPUT_109_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_109_PIN();
      break;
    case OPTO_110:
      this->_device   = DIGITAL_INPUT_110_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_110_PIN();
      break;
    case OPTO_111:
      this->_device   = DIGITAL_INPUT_111_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_111_PIN();
      break;
    case OPTO_112:
      this->_device   = DIGITAL_INPUT_112_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_112_PIN();
      break;
    case OPTO_113:
      this->_device   = DIGITAL_INPUT_113_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_113_PIN();
      break;
    case OPTO_114:
      this->_device   = DIGITAL_INPUT_114_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_114_PIN();
      break;
    case OPTO_115:
      this->_device   = DIGITAL_INPUT_115_DEVICE();
      this->_gpioPin  = DIGITAL_INPUT_115_PIN();
      break;
    default:
      g_errorHandler->registerError(ErrorHandler::INVALID_OPTION_IN_SWITCH_STMT,
                                    __FILE__,__LINE__);
      break;
  }
  Opto::_configurePin();

}

Opto::Opto(Name name, PullupType pullupType) 
  : DigitalInput::DigitalInput(),
    _kMaxNumObservers(12),
    _name(name)
{
  _pullupType = pullupType;
  switch (name) {
    case OPTO_0:
      this->_gpioPort = DIGITAL_INPUT_0_PORT();
      this->_gpioPin  = DIGITAL_INPUT_0_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_1:
      this->_gpioPort = DIGITAL_INPUT_1_PORT();
      this->_gpioPin  = DIGITAL_INPUT_1_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_2:
      this->_gpioPort = DIGITAL_INPUT_2_PORT();
      this->_gpioPin  = DIGITAL_INPUT_2_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_3:
      this->_gpioPort = DIGITAL_INPUT_3_PORT();
      this->_gpioPin  = DIGITAL_INPUT_3_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_4:
      this->_gpioPort = DIGITAL_INPUT_4_PORT();
      this->_gpioPin  = DIGITAL_INPUT_4_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_5:
      this->_gpioPort = DIGITAL_INPUT_5_PORT();
      this->_gpioPin  = DIGITAL_INPUT_5_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_6:
      this->_gpioPort = DIGITAL_INPUT_6_PORT();
      this->_gpioPin  = DIGITAL_INPUT_6_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_7:
      this->_gpioPort = DIGITAL_INPUT_7_PORT();
      this->_gpioPin  = DIGITAL_INPUT_7_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_8:
      this->_gpioPort = DIGITAL_INPUT_8_PORT();
      this->_gpioPin  = DIGITAL_INPUT_8_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_9:
      this->_gpioPort = DIGITAL_INPUT_9_PORT();
      this->_gpioPin  = DIGITAL_INPUT_9_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_10:
      this->_gpioPort = DIGITAL_INPUT_10_PORT();
      this->_gpioPin  = DIGITAL_INPUT_10_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_11:
      this->_gpioPort = DIGITAL_INPUT_11_PORT();
      this->_gpioPin  = DIGITAL_INPUT_11_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_12:
      this->_gpioPort = DIGITAL_INPUT_12_PORT();
      this->_gpioPin  = DIGITAL_INPUT_12_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_13:
      this->_gpioPort = DIGITAL_INPUT_13_PORT();
      this->_gpioPin  = DIGITAL_INPUT_13_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_14:
      this->_gpioPort = DIGITAL_INPUT_14_PORT();
      this->_gpioPin  = DIGITAL_INPUT_14_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_17:
      this->_gpioPort = DIGITAL_INPUT_17_PORT();
      this->_gpioPin  = DIGITAL_INPUT_17_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_18:
      this->_gpioPort = DIGITAL_INPUT_18_PORT();
      this->_gpioPin  = DIGITAL_INPUT_18_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_19:
      this->_gpioPort = DIGITAL_INPUT_19_PORT();
      this->_gpioPin  = DIGITAL_INPUT_19_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_20:
      this->_gpioPort = DIGITAL_INPUT_20_PORT();
      this->_gpioPin  = DIGITAL_INPUT_20_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_21:
      this->_gpioPort = DIGITAL_INPUT_21_PORT();
      this->_gpioPin  = DIGITAL_INPUT_21_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_22:
      this->_gpioPort = DIGITAL_INPUT_22_PORT();
      this->_gpioPin  = DIGITAL_INPUT_22_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_23:
      this->_gpioPort = DIGITAL_INPUT_23_PORT();
      this->_gpioPin  = DIGITAL_INPUT_23_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_24:
      this->_gpioPort = DIGITAL_INPUT_24_PORT();
      this->_gpioPin  = DIGITAL_INPUT_24_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_25:
      this->_gpioPort = DIGITAL_INPUT_25_PORT();
      this->_gpioPin  = DIGITAL_INPUT_25_PIN();
      _isInterruptCapable = false;
      break;
    case OPTO_25A:
      this->_gpioPort = DIGITAL_INPUT_25A_PORT();
      this->_gpioPin  = DIGITAL_INPUT_25A_PIN();
      _isInterruptCapable = false;
      break;
    case IN_TIM1_CH1:
      this->_gpioPort = IN_TIM1_CH1_PORT();
      this->_gpioPin  = IN_TIM1_CH1_PIN();
      _isInterruptCapable = false;
      break;
    case IN_TIM1_CH2:
      this->_gpioPort = IN_TIM1_CH2_PORT();
      this->_gpioPin  = IN_TIM1_CH2_PIN();
      _isInterruptCapable = false;
      break;
    case IN_TIM1_CH3:
      this->_gpioPort = IN_TIM1_CH3_PORT();
      this->_gpioPin  = IN_TIM1_CH3_PIN();
      _isInterruptCapable = false;
      break;
    case IN_TIM1_CH4:
      this->_gpioPort = IN_TIM1_CH4_PORT();
      this->_gpioPin  = IN_TIM1_CH4_PIN();
      _isInterruptCapable = false;
      break;
    default:
      this->_gpioPort = NULL;
      this->_gpioPin  = 0;
      _isInterruptCapable = false;
      g_errorHandler->registerError(ErrorHandler::INVALID_OPTION_IN_SWITCH_STMT,
                                    __FILE__, __LINE__);
      break;
  }
  // opto interrupts are all rising edge
  _currentTrigger = _isInterruptCapable ? RISING : NONE;

  // initialize observers to NULL (no observers)
  _obs     = new OptoObserver*[_kMaxNumObservers];
  _trigger = new Edge[_kMaxNumObservers];
  for (int i = 0; i < _kMaxNumObservers; i++) {
    _obs[i]     = NULL;
    _trigger[i] = _currentTrigger;
  }
  Opto::_configurePin();
}

Opto::Opto(GPIO gpio, PullupType pullupType)
  : DigitalInput::DigitalInput(),
    _kMaxNumObservers(12),
    _gpio(gpio),
    _pullupType(pullupType)
{
  this->_gpioPort = StmGpio::port(gpio);
  this->_gpioPin  = StmGpio::pin(gpio);
  _isInterruptCapable = false;

  // opto interrupts are all rising edge
  _currentTrigger = _isInterruptCapable ? RISING : NONE;

  // initialize observers to NULL (no observers)
  _obs     = new OptoObserver*[_kMaxNumObservers];
  _trigger = new Edge[_kMaxNumObservers];
  for (int i = 0; i < _kMaxNumObservers; i++) {
    _obs[i]     = NULL;
    _trigger[i] = _currentTrigger;
  }
  Opto::_configurePin();
}

bool Opto::canUseWithTrigger(Edge trigger) {
  // check that the opto is not already in use (with a different trigger)
  bool alreadyInUse = false;
  for (int i = 0; !alreadyInUse && (i < _kMaxNumObservers); i++) {
    if ((_obs[i] != NULL) && (_trigger[i] != trigger)) {
      alreadyInUse = true;
    }
  }
  return !alreadyInUse;
}

bool Opto::tooManyObservers() {
  bool freeSpotAvailable = false;
  for (int i = 0; !freeSpotAvailable && (i < _kMaxNumObservers); i++) {
    if (_obs[i] == NULL) {
      freeSpotAvailable = true;
    }
  }
  return !freeSpotAvailable;
}

void Opto::setInterruptTrigger(Edge trigger) {
  // this is allowed only if the opto is not in use!
  if (this->canUseWithTrigger(trigger)) {
    DigitalInput::setInterruptTrigger(trigger);
    return;
  } else {
    g_errorHandler->registerError(ErrorHandler::OPTO_IN_USE_CANNOT_CHANGE_TRIGGER, 
                                  __FILE__, __LINE__);
    return;
  }
}

void Opto::registerObserver(OptoObserver* observer, Edge trigger) {
  if (!_isInterruptCapable) {
    return;
  }
  if ((trigger != RISING) && (trigger != FALLING)) {
    return; 
  }
  if (!this->canUseWithTrigger(trigger)) {  
    g_errorHandler->registerError(ErrorHandler::OPTO_IN_USE_CANNOT_CHANGE_TRIGGER, 
                                  __FILE__, __LINE__); 
    return;
  }

  bool registered = false;
  for (int i = 0; !registered && (i < _kMaxNumObservers); i++) {
    // already registered?
    if ((_obs[i] == observer) && (_trigger[i] = trigger)) {
      registered = true;
    }
    // free spot?
    if (_obs[i] == NULL) {
      DigitalInput::setInterruptTrigger(trigger);
      _obs[i] = observer;
      _trigger[i] = trigger;
      registered = true;
    }
  }
  if (!registered) {
    g_errorHandler->registerError(ErrorHandler::TOO_MANY_OPTO_OBSERVERS, 
                                  __FILE__, __LINE__);
  }
}

void Opto::unregisterObserver(OptoObserver* observer) {
  for (int i = 0; i < _kMaxNumObservers; i++) {
    if (_obs[i] == observer) {
      _obs[i] = NULL;
    }
  }
}

void Opto::interruptOccurred_ISR() {
  for (int i = 0; i < _kMaxNumObservers; i++) {
    if (_obs[i]) {
      _obs[i]->optoTransitionOccurred_ISR(_name, _trigger[i]);
    }
  }
}


void
Opto::_configurePin(){
  GPIO_InitTypeDef GPIO_InitStruct;
  if(this->_gpioPort){
    GPIO_InitStruct.Pin = this->_gpioPin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    // pullup/pulldown setting
    uint32_t gpioPullType;
    switch (_pullupType) {
      case PULL_UP:
        gpioPullType = GPIO_PULLUP;
        break;
      case PULL_DOWN:
        gpioPullType = GPIO_PULLDOWN;
        break;
      case NO_PULL:
      default:
        gpioPullType = GPIO_NOPULL;
        break;
    }
    GPIO_InitStruct.Pull = gpioPullType;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(this->_gpioPort, &GPIO_InitStruct);
  }
}
