// ---------------------------------------------------------------------------
// beanGate.h
//
// Description: Base class for bean exit/load/drop
//
// Created: 2021-2-8
// ---------------------------------------------------------------------------

#pragma once

#include "constants.h"
#include "opto.h"

class BeanGate {

  public:
    enum SelfTestStatus{
      Success = 0,
      SelfTestPending,
      ErrorState,
      ErrorOpen,
      ErrorClose,
      ErrorUnknown,
    };

    enum Status {
      Open    = Constants::BH_IS_OPEN,
      Unknown = Constants::BH_IS_UNKNOWN,
      Closed  = Constants::BH_IS_CLOSED,
      Both    = Constants::BH_IS_BOTH,
      Error   = Constants::BH_IS_ERROR,
    };

    enum COMMAND {
      INIT,
      HOME,
      OPEN,
      CLOSE,
      STOP,
      RESET,
      CLOSE_UNCONDITIONAL,
    };

    BeanGate() {};
    virtual ~BeanGate() {};
   
    virtual SelfTestStatus runBIST( Status stCmd, char *msgBuffer, int bufferLen ) { return ErrorUnknown; } ;

    char gateStatusChar(BeanGate::Status);

    Status getStatusFromCommand(COMMAND command){
      Status expectedStatus;
      switch(command){
        case INIT:
        case HOME:
        case CLOSE:
        case STOP:
        case RESET:
        case CLOSE_UNCONDITIONAL:
        default:
          expectedStatus = Closed;
          break;
        case OPEN:
          expectedStatus = Open;
          break;
      }
      return expectedStatus;
    };

protected:

    bool          _bistRunning = false;
    uint32_t      _actionStartTime = 0;
    uint32_t      _actionMaxTime = 0;

    Status        _desiredState = Unknown;

    void initAST( Status desiredState ) {_actionStartTime = DelayTimer::time();  _desiredState = desiredState; };

};

