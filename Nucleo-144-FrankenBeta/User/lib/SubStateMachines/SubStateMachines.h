#ifndef SUB_STATES
#define SUB_STATES

#include "StateMachineEvent.h"
#include "stm32f4xx_hal.h"
#include "SmartTimer.h"
#include <stdint.h>
//give debug serial access through ARM semihosting
#ifdef MONITOR_DEBUG
#include <stdio.h>
// #define LOG(...) printf(__VA_ARGS__  "\r\n")
#define LOG(fmt, ...) do { \
    printf(fmt "\r\n", ##__VA_ARGS__); \
} while (0)
#else
#define LOG(...) asm("nop")
#endif


class Kiosk; //forward declaration to break circular dependency

// Base class for internal state machines
//
class SubStateMachine {
public:
    SubStateMachine(RingBuffer * queue){
      _externalEventManager.init(queue);
      // _internalRingBuffer = RingBuffer();

    };
    
    SubStateMachine() {};

    virtual void run(EventManager::Event externalEvent, uint32_t curTime){}; // Execute one iteration of the state machine

protected:
    const uint32_t millisecond = 1000; //delayTimer runs in micros

    RingBuffer _internalRingBuffer = RingBuffer(); //make this dependency injected!      
    // EventManager _internalEventManager = EventManager(&_internalRingBuffer);
    EventManager _externalEventManager = EventManager(); 
};


// class EntryStateMachine : public SubStateMachine {
// public:
//     EntryStateMachine(RingBuffer * queue) : SubStateMachine(queue) {
//       currentState = State::ENTRY;
//       nextState = currentState;
//     };
//
//     void run(Event event, uint32_t curTime) override;  
//     
//     enum class State {
//         ENTRY,
//         MAIN,
//         EXIT
//     };
//
// private:
//  
//     
//     State currentState;
//     State nextState;
//   
//     SmartTimer _timer1 = SmartTimer(&_externalEventManager);
// };

#endif // SUB_STATES 
