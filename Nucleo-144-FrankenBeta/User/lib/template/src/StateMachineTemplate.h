#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include "StateMachineEvent.h"

//give debug serial access through ARM semihosting
#ifdef MONITOR_DEBUG
// #define LOG(...) printf(__VA_ARGS__  "\r\n")
#define LOG(fmt, ...) do { \
    printf(fmt "\r\n", ##__VA_ARGS__); \
} while (0)
#else
#define LOG(...) asm("nop")
#endif

class StateMachine {
public:
    StateMachine();

    EventManager::Event run(EventManager::Event event); // Execute one iteration of the state machine
    // EventManager::Event run(){
    //     return run(EventManager::Event::NO_EVENT);
    // }



private:
    enum class State {
        ENTRY,
        MAIN,
        EXIT
    };

    static State currentState;
    static State nextState;

    // State-specific functions
    static EventManager::Event entryState(EventManager::Event event);
    static EventManager::Event  mainState(EventManager::Event event);
    static EventManager::Event  exitState(EventManager::Event event);
};




#endif // STATE_MACHINE_H
