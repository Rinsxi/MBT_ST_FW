#include "BluCoolingTray.h"

void
BluCoolingTray::_stop(){
  if (!_motor_driver) return;
  _motor_driver->setCurrentPositionInSteps(0);
  _motor_driver->setTargetPositionInSteps(0);
  _motor_driver->processMovement();

  _motor_driver->disableDriver();
}

bool
BluCoolingTray::runMotor(){
  if (!_motor_driver) return false;
  return _motor_driver->processMovement();
}
