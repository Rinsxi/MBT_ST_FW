
#pragma once

#include "constants.h"
#include "hwPwm.h"
#include "opto.h"
#include "beanGate.h"
#include "systemMonitor.h"

class BeanExit : public BeanGate{
  public:

    enum TYPE {
      V1_ALL_MOTION_EZ17 = Constants::BX_V1_ALL_MOTION_EZ17,
      V2_ALL_MOTION_EZ23 = Constants::BX_V2_ALL_MOTION_EZ23,
      V3_SERVO           = Constants::BX_V3_SERVO,
      V4_ALL_MOTION_EZ23 = Constants::BX_V4_ALL_MOTION_EZ23,
      V5_ALL_MOTION_EZ23 = Constants::BX_V5_ALL_MOTION_EZ23,
      V6_ALL_MOTION_EZ23 = Constants::BX_V6_ALL_MOTION_EZ23,
      V7_PNEUMATIC       = Constants::BX_V7_PNEUMATIC,
      V8_PNEUMATIC_Q     = Constants::BX_V8_PNEUMATIC_Q,
      V9_PNEUMATIC_R     = Constants::BX_V9_PNEUMATIC_R,
      V10_PNEUMATIC_R    = Constants::BX_V10_PNEUMATIC_R,
      NO_EXIT            = Constants::BX_NO_EXIT,
    };

    BeanExit(TYPE const, DigitalOutput * const close, DigitalOutput * const open, Opto * const notSensor1, Opto * const notSensor2);
    ~BeanExit(){};

    void exec(const COMMAND);
    BeanGate::Status status();
    char statusChar();
    void enable(bool const);
    SelfTestStatus runBIST( Status stCmd, char *msgBuffer, int bufferLen );
    void pollTask( );

    // Upgrade type on the fly. Only allow downgrade if both the option and constant are V9 (old type)
    void updateType(const bool enableDualExitSensors){ 
      if( NO_EXIT != _type ){
        _type = 
        (enableDualExitSensors || BeanExit::V10_PNEUMATIC_R == BeanExit::TYPE(Constants::beanExitVersionNr(Config::id()))) 
        ? BeanExit::V10_PNEUMATIC_R : BeanExit::V9_PNEUMATIC_R;
      }
    };

  private:
    TYPE          _type;
    DigitalOutput *_close, *_open;
    Opto          *_notSensor1; // close sensor
    Opto          *_notSensor2; // open sensor or a second close sensor

                                // Check the second closed sensor if it exists
    bool          _isClosed() { return (not _notSensor1->state()) 
                                    && (V10_PNEUMATIC_R == _type ? (not _notSensor2->state()) : true ); };
    bool          _isOpen()   { return (V10_PNEUMATIC_R == _type) ? ( not _isClosed() ) : ( not _notSensor2->state() ); };
    
    bool      _enable;
    const uint32_t      _beanExitActionMaxTime = (3 * 1000 * 1000); 
    void runAST( );
};



