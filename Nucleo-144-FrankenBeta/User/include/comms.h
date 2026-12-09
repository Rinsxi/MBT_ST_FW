// ---------------------------------------------------------------------------
// Comms.h
//    
// Description: Generic comms base class.
//
// Created: 1/11/2017
// ---------------------------------------------------------------------------

#pragma once

class Comms {
public:
  Comms();
  ~Comms() {};

  static const int commStrLen = 48;

  bool present() const { return _present; }
  void present(const bool val) { _present = val; }

private:
  // components
  bool _present;
};
