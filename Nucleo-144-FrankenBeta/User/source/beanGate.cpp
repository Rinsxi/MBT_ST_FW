// ---------------------------------------------------------------------------
// beanGate.cpp
//
// Description: Base class for bean exit/load/drop
//
// Created: 2022-6-16
// ---------------------------------------------------------------------------

#include "beanGate.h"
#include "systemMonitor.h"

char 
BeanGate::gateStatusChar(BeanGate::Status status)
{
  switch(status){
    case Closed:
      return 'C';
    case Open:
      return 'O';
    case Unknown:
      return '?';
    case Both:
      return 'B';
    default:
      return ' ';
  }
}