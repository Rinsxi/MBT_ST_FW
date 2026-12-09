// ---------------------------------------------------------------------------
// modCommand.h
//    
// Description: Hardening for modbus VFD command/response pairing
//
// Created: 8/16/2019 Copenhagen
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "modbusVFD.h"
#include "ModValue.h"
#include "ModCommand.h"

class ModCommand {
public:

  // -- constants
  ModCommand(){};   // leave breadcrumbs for debugging
  ~ModCommand() {};

  ModbusVFD::DevSelect _nodeIndex;
  ModbusVFD::Command   _cmdIndex; 
  uint16_t             _pendingRegister;
  ModValue             _pendingValue;
  bool                 _noErrorLogging;

  ModCommand *         _link;           // cheap (no alloc) link list...
};
