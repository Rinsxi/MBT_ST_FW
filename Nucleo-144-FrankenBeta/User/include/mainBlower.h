
#pragma once

#include "motor.h"
#include "systemMonitor.h"
#include "hwPwm.h"
#include "Motor-MCT8329a.h"
#include "delayTimer.h"

class MainBlower : public Motor {
  public:

    enum Command {
      NONE=0,
      START,
      STOP,
      SETSPEED,
      FORWARD,
      REVERSE,
    };

    MainBlower( HwPwm* hwPwm) : MainBlower( nullptr, hwPwm) {};
    MainBlower( BodineMotor* mbBodine, HwPwm* hwPwm = nullptr);
    ~MainBlower(){};

    void setMaxSpeed( int const val ){ 
      // if(_mbSerial){
      //   _mbSerial->setMaximumSpeed(ModbusVFD::MAIN_BLOWER, val);
      // }else{
        _maxPWM = val; 
      // }
    };

    // Features only available from VFD's
    // bool getDirection( int &dir )    { return _mbSerial ? _mbSerial->getDirection(ModbusVFD::MAIN_BLOWER, dir)    : 0 ;};
    // bool getCurrent(float &current)  { return _mbSerial ? _mbSerial->getCurrent( ModbusVFD::MAIN_BLOWER, current) : 0 ;}; 
    // bool getFreqFromRPM( int &freq ) { return _mbSerial ? _mbSerial->getFreqFromRPM( ModbusVFD::MAIN_BLOWER, freq): 0 ;};
    bool   isMotorHealthy();

    Status initialize() {return Success;};
    //Setters
    Status setState(const State state, const bool log, const int speed = 0);
    Status setDirection(const State state, const bool log);
    Status setSpeed(const int speed, const bool log);

    Status setState(const State state, const int speed = 0) {return setState(state, true, speed);};
    Status setDirection(const State state) {return setDirection(state, true);};
    Status setSpeed(const int speed)  {return setSpeed(speed, true); };

    char* name() override { return const_cast<char*>(_logHeader()); }
    bool toggleLogging() { _logging = !_logging; return _logging; }
    Status runBist(State direction, int speed, char *errorMsgBuffer, int bufferLen);

    static constexpr int  pollPeriod_ms() {return PollPeriod_ms; };
    void  pollTask();

  private:
    void updateSpeed();

    BodineMotor* _mbBodine      {nullptr};
    const char* _logHeader() const { return _mbBodine ? "Bodine MainBlower" : "PWM MainBlower"; }

    const uint32_t _steadyStateTime = (12*1000*1000);  //Max time in us for motor gets to steaddy-state speed and registers are read.
    
    // MCT8329a_BldcDriver::PinList _mainBlowerPins;
    // void _configurePins();
   
    HwPwm*       _hwPwm         {nullptr};


    Motor::Status runAST(MsgType msgType, char *errorMsgBuffer = NULL, int bufferLen = 0);

    static uint32_t const PollPeriod_ms       {100};
    uint32_t                   pollTick            {0};
    int32_t const        SpeedChangePerTick  {500 / (4000/PollPeriod_ms)}; // Take 4 seconds to go from 0 to 500
    uint32_t const        RampThreshold       {500};                        // Only throttle below 500 (50%)

    int             _newSpeedRequest    {0};
    static constexpr int       MAX_SPEED            {1000};
    static constexpr int       MIN_SPEED            {1};
    bool            _logging             {false};
    uint32_t        _speedOkLogTimer     {0};


};



