#include "StateMachineTemplate.h"
#include <iostream>

StateMachine::State StateMachine::currentState = State::ENTRY;
StateMachine::State StateMachine::nextState = State::ENTRY;

StateMachine::StateMachine() {}

EventManager::Event StateMachine::run(EventManager::Event event) {
    nextState = currentState; // Initialize nextState with the current state

    switch (currentState) {
        case State::ENTRY:
            entryState(event);
            break;

        case State::MAIN:
            mainState(event);
            break;

        case State::EXIT:
            exitState(event);
            break;
    }

    currentState = nextState; // Update currentState with the value of nextState
    return event;
}

// void StateMachine::stop() {
//     nextState = State::EXIT;
// }

EventManager::Event StateMachine::entryState(EventManager::Event event) {
    LOG("ENTRY state");
    // Add your code for the ENTRY state here
    nextState = State::MAIN; // Transition to MAIN state
    return event;
}

EventManager::Event StateMachine::mainState(EventManager::Event event) {
    LOG("MAIN state");
    // Add your code for the MAIN state here
    nextState = State::EXIT; // Transition to EXIT state
    return event;
}

EventManager::Event StateMachine::exitState(EventManager::Event event) {
    LOG("EXIT state");
    // Add your code for the EXIT state here
    return event;
}
