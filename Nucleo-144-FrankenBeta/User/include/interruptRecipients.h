// ---------------------------------------------------------------------------
// interruptRecipients.h
//    
// Description: Contains pointers to the various application-level objects
//   that need to be notified of interrupts.
//
// Created: 9/1/2015
// ---------------------------------------------------------------------------

#pragma once

#include "serialPortAsync.h"
#include "notificationScheduler.h"
#include "controller.h"
#include "limiter.h"
#include "swPwm.h"
#include "coolerBlower.h"


struct InterruptRecipients {
  SerialPortAsync* hostPort;
  SerialPortAsync* debugPort;
  SerialPortAsync* bluPort;
  PID             *air;
  PID             *roast;
  PID             *cat;
  PID             *blower;
  SwPwm           *airPWM;
  Motor           *coolerBlower;
  NotificationScheduler* notificationScheduler;
};
