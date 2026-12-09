#pragma once

#include <cstdint>
#include "halHandles.h"


class RingBuffer  {
public:
  RingBuffer(){};

  uint8_t getValue(){
    // this logic should be tested
    if (_head == _tail && !_isFull) {return 0;} //empty queue

    uint8_t returnEvent = _queue[_head];
    _head++;
    _head = _head % QUEUE_SIZE;

    _isFull = false; //space made on queue

    return returnEvent;
  };
  
  bool addValue(uint8_t value){
    // fail if queue is full
    if(_isFull) { return false; };
    
    // __disable_irq();
    // disable all interrupts except p0 (just motors)
    uint32_t oldBasePriority = __get_BASEPRI();
    uint32_t newBasePriority = 1U << (8 - __NVIC_PRIO_BITS);
    __set_BASEPRI(newBasePriority);

    _queue[_tail] = value;
    _tail++;
    _tail = _tail % QUEUE_SIZE;

    if(_tail == _head){ _isFull = true; };
    
    __set_BASEPRI(oldBasePriority);
    //   __enable_irq();
    
    return true;
  };

  void flushBuffer(){
    _head = _tail;
    _isFull = false;
  }
  // void emitEvent(); 

private:
  bool _isFull = false;
  static const int QUEUE_SIZE = 128;
  uint8_t _queue[QUEUE_SIZE];
  int _head = 0;
  int _tail = 0;

};

// some modules need to be able to send events to the queue
// without permission to get items from it.
//

class EventManager {

  public:
    enum class Event : uint8_t {
      NO_EVENT,
      STATE_FINISHED,
      STATE_TICK,
      
      TRANSITION_RESET,
      TRANSITION_STANDBY,
      TRANSITION_INIT,
      TRANSITION_READY,
      TRANSITION_PREHEAT,
      TRANSITION_ROAST,
      TRANSITION_COOL,
      TRANSITION_SHUTDOWN,
      TRANSITION_ERROR,
      TRANSITION_OFFLINE,
      TRANSITION_PURGE,

      BEANS_PURGED_FROM_DRUM,

      WAITING_FOR_COOLING_TRAY,
      COOLING_COMPLETE,
      BLU_HOPPER_LOADED,
      BLU_LOAD_FAILED,
      BLU_LOAD_INTERRUPTED,
      BLU_COOLING_TRAY_EXIT
    };

    constexpr static char const * const _eventStr[]{
      "0",
      "ST_FINISH", 
      "",
      "TR_RST",
      "TR_STNDBY",
      "TR_INIT",
      "TR_RDY",
      "TR_PREHEAT",
      "TR_ROAST",
      "TR_COOL",
      "TR_SHTDWN",
      "TR_ERR",
      "TR_OFFLINE",
      "TR_PURGE",
      "BEANS_PURGED",
      "WAIT_4_TRY",
      "COOL_CMP",
      "HOPPER_LD",
      "LOAD_FAIL",
      "LOAD_STOPPED",
      "TRAY_EMPTIED"
    };

    EventManager(){};

    EventManager(RingBuffer * queue) : _queuePtr(queue){};
    
    void init(RingBuffer * queue);

    Event getEvent();
    
    bool emitEvent(uint8_t event); 

    bool emitEvent(Event event);

    void clearAllEvents(){
      _queuePtr->flushBuffer();
    }

  protected:
    RingBuffer * _queuePtr;
};

