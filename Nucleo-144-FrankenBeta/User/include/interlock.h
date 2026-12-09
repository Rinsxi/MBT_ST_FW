// --------------------------------------------------------------------------
//  interlock.cpp
//
//  Description: Interlock reporting
//
//  Bill Fox, 21 January 2021
//
// --------------------------------------------------------------------------
#pragma once
#include <cstddef>
#include <cstdint>
#include <atomic>

#include "opto.h"
#include "options.h"

/*
 * Interlock module manages and monitors an interlock chain on the high
 * side of the relay and SSR path. If any interlock opens, high-side power
 * cannot be delivered to the relay and SSR.
 *
 * Because the interlocks are in series, an open interlock high in the
 * chain causes all downstream links to appear broken. Only the highest
 * open interlock in the chain is reported.
 *
 * Circuit chain (top to bottom):
 *
 *                   +24V SUPPLY
 *                        |
 *         [IL1 (temp/opto/or other interlock)]
 *                        |
 *         [IL2 (temp/opto/or other interlock)]
 *                        |
 *         [IL3 (temp/opto/or other interlock)]
 *                        |
 *                     (RELAY)
 *                        |
 *                      [SSR]
 *                        |
 *                       GND
 */

class Interlock {
  public:

    enum class InterlockList : uint16_t
    {
      MainHeaterTemp = 0,
      RelayCoilPositive,
      RelayCoilNegative,
      NumInterlocks
    }; 

    static const size_t NumInterlocksMax  {4};

    Interlock(bool const enable);

    ~Interlock();

    // setter
    void enable( bool const enable ){ _enable = enable; };
    void set_goToOn( bool const goToOn )
    {
      _goToOn = goToOn;
    }

    // getters
    bool enable(){ return _enable; };
    const char * name( size_t index ){
      return index < static_cast<size_t>(InterlockList::NumInterlocks) ? _nameStrings[index] : "All Safe";
    };


    // logMsg returns "SAFE " when all interlocks are safe, else
    // if EnableInterlockFailDesciption is off, returns "FAIL?",
    // else returns the respective _nameShortStrings name.       
    const char * logMsg();

    // safe returns true when all interlocks are asserted as safe
    // If one is unasserted, that index is returned in status
    // if safe, status is one beyond the index of the last sensor
    bool safe(size_t & linkStatus);
    bool safe(){size_t linkStatus; return safe(linkStatus);};

    bool isBroken(void);
    bool isLinkBroken(uint32_t index);
    void muteLink(InterlockList link);
    void unmuteLink(InterlockList link);

    void pollTask( bool const blowerOnState ){ this->runAST( blowerOnState); };

  private:

    Opto _chain[static_cast<size_t>(InterlockList::NumInterlocks)]{Opto(GPIO::HTR_THERM_IN_GPIO), Opto(GPIO::IL_FUTURE_GPIO), Opto(GPIO::RLY_COIL_IN_GPIO)};
    bool _linkMuted[static_cast<size_t>(InterlockList::NumInterlocks)]{false, false, false};
    const char * _nameStrings [static_cast<size_t>(InterlockList::NumInterlocks)]{"Main Heater Temperature", "Relay Coil+", "Relay Coil -"};
    const char * _nameShortStrings [static_cast<size_t>(InterlockList::NumInterlocks)]{"FAILH", "FAILF", "FAILB"};
    EventID _alarms[static_cast<size_t>(InterlockList::NumInterlocks)]{EventID::InterlockMainHeater, EventID::InterlockAuxHeater, EventID::InterlockBlower};

    bool      _enable;
    

    void runAST( bool const blowerOnState );

    bool      _goToOn {false};


    bool      _blowerOnState  {false};  // cached blower on state

};
