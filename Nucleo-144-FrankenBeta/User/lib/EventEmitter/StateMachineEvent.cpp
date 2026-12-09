#include "StateMachineEvent.h"

void EventManager::init(RingBuffer * queue) {
  _queuePtr = queue;
}

EventManager::Event EventManager::getEvent(){
  return static_cast<Event>(_queuePtr->getValue());
}

bool EventManager::emitEvent(Event event){
  return _queuePtr->addValue(static_cast<uint8_t>(event));
};

bool EventManager::emitEvent(uint8_t event) {  
  return _queuePtr->addValue(event);
};

