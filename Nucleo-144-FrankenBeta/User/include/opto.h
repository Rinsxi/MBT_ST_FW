// ---------------------------------------------------------------------------
// opto.h
//    
// Description: Handles optosensors.
//
// Created: 8/24/2015
// ---------------------------------------------------------------------------

#pragma once

#include "digitalInput.h"
#include "stmGpio.h"

class OptoObserver;

class Opto : public DigitalInput {
public:
  enum Name {
    OPTO_0            = 0,
    USER_SW           = OPTO_0,
    USER_PUSH_BUTTON  = OPTO_0,
    OPTO_1,     // 1
    OPTO_2,     // 2
    OPTO_3,     // 3
    OPTO_4,     // 4
    OPTO_5,     // 5
    OPTO_6,     // 6
    OPTO_7,     // 7
    OPTO_8,     // 8
    OPTO_9,     // 9
    OPTO_10,    // 10
    OPTO_11,    // 11
    OPTO_12,    // 12
    OPTO_14,    // 13
    OPTO_15,    // 14
    OPTO_16,    // 15
    OPTO_17,    // 16
    OPTO_18,    // 17
    OPTO_19,    // 18
    OPTO_20,    // 19
    OPTO_22,    // 20
    OPTO_23,    // 21
    OPTO_24,    // 22
    OPTO_25,    // 23
    OPTO_25A,   // 24
    OPTO_100,   // 25 // OPTO_100, OPTO_101... are IO Expander pins
    OPTO_101,   // 26
    OPTO_102,   // 27
    OPTO_103,   // 28
    OPTO_104,   // 29
    OPTO_105,   // 30
    OPTO_106,   // 31
    OPTO_107,   // 32
    OPTO_108,   // 33
    OPTO_109,   // 34
    OPTO_110,   // 35
    OPTO_111,   // 36
    OPTO_112,   // 37
    OPTO_113,   // 38
    OPTO_114,   // 39
    OPTO_115,   // 40
    IN_TIM1_CH1,// 41
    IN_TIM1_CH2,// 42
    IN_TIM1_CH3,// 43
    IN_TIM1_CH4,// 44
    OPTO_21,    // 45         // must add at the end so we don't change earlier assignments
    NUM_OPTOS,
    NULL_OPTO = NUM_OPTOS,
    // Move any of the optos below that get used as discrete digital inputs
    // above the NUM_OPTOS to make active. This way they can be used as 
    // alternate functions since these won't be configured here
    OPTO_13,
  };

  enum PullupType {
    PULL_UP,
    PULL_DOWN,
    NO_PULL,
  };

  Opto(Name const name, PullupType pullupType = PULL_UP);
  Opto(Name const name, PCF8575 *const device);
  Opto(GPIO const name, PullupType pullupType = PULL_UP);
  ~Opto() {};

  Name name() { return _name; }
  bool canUseWithTrigger(Edge trigger);
  bool tooManyObservers();

  void setInterruptTrigger(Edge trigger); // override of base class function

  void registerObserver(OptoObserver* observer, Edge trigger);
  void unregisterObserver(OptoObserver* observer);

  void interruptOccurred_ISR();


private:
  // constants
  int _kMaxNumObservers;

  // state
  Name        _name;
  GPIO        _gpio;
  PullupType  _pullupType;

  // observers
  OptoObserver** _obs;      // array of OptoObserver pointers
  Edge*          _trigger;  // array of triggers, one for each observer


  void          _configurePin();
};


class OptoObserver {
public:
  OptoObserver() {};
  ~OptoObserver() {};
  virtual void optoTransitionOccurred_ISR(Opto::Name name, 
                                          Opto::Edge edge) = 0; // pure virtual
};

