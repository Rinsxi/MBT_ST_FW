/**
 *******************************************************************************
 * @file    heater.hpp
 * @author  Hugo Quiroz
 * @date    2026-02-25 04:14:19
 * @brief   
 *******************************************************************************
 */

#ifndef HEATER_HPP
#define HEATER_HPP

/*******************************************************************************
 * INCLUDES
*******************************************************************************/
#include "highVoltage.h"
#include "acVoltage.h"
#include "swPwm.h"

/*******************************************************************************
 * MACROS AND DEFINES
*******************************************************************************/

/*******************************************************************************
 * CLASS & TYPEDEFS
*******************************************************************************/
class Heater 
{

    public:
        enum class HeaterState
        {
            Unknown,
            InterlockTripped,
            Transition,
            On,
            Off,
            Shorted,
            Degraded,
            NumStates
        };

        static constexpr const char* HeaterStateStrings[static_cast<int>(HeaterState::NumStates)] = 
        {
            "Unknown",
            "InterlockTripped",
            "Transition",
            "On",
            "Off",
            "Shorted",
            "Degraded",
        };


        Heater(SwPwm & heaterSSRPWM, AcVoltage & acVoltage, HighVoltage & highVoltage);
        ~Heater();
        void pollTask();
        bool setHeaterState(HeaterState desiredState);
        bool toggleHeaterLogs();

        /* given that current only updates once per second, we can only poll at most once per second */
        static int const _pollPeriodUs      {DelayTimer::secondsToMicroseconds(1u/*seconds*/)}; 
    
    private:
        AcVoltage & _acVoltage;
        HighVoltage & _highVoltage;
        SwPwm & _heaterSSRPwm;
        HeaterState _prevActualHeaterState {HeaterState::Unknown};
        HeaterState _actualHeaterState {HeaterState::Off};
        HeaterState _expectedHeaterState {HeaterState::Off};
        HeaterState _prevExpectedHeaterState {HeaterState::Unknown};
        bool _firstCheckSinceExpectedOnEntry {true};
        float _heaterCurrent {0.0f};
        /*
            zero current threshold is a boundary used to differetiate between
            zero current (heater effectively off) and very low current (heater on but degraded but still 
            technically on)
        */
        float _heaterZeroCurrentThreshold {0.0f};
        /*
            reasonable and expected error due to high voltage suchj that if we are on 
            220V we can expect to see +/- 15% error in that voltage and this is 
            propagated into our current reading as well.
        */
        float const currentReadingErrorPercent {0.15f};
        /*
            maximum and minimum heater current boundaries are calculated based on the expected error percentage
            and the AC voltage measurements. These boundaries are used to determine the heater's actual states.
        */
        float maxHeaterCurrent {0.0f};
        float minHeaterCurrent {0.0f};

        bool _heaterLogsEnabled {false};

        typedef struct
        {
            uint32_t pollingFreq;
            uint32_t timestamp;
            uint32_t errCount;
            HeaterState state;
        }HeaterErrStruct_t;

        /* 
            If heater is off unexpectedly we can poll and attempt corrective action every 2s 
            and after 10 error counts we can take more severe action.
        */
        HeaterErrStruct_t _htrStuckOff {(DelayTimer::secondsToMicroseconds(2u/*seconds*/)) , 0, 0, HeaterState::Off};

        /*
            If heater is on unexpectedly we can poll and attempt corrective action every 1s
            and after 10 error counts we can take more severe action.
        */
        HeaterErrStruct_t _htrStuckOn {(DelayTimer::secondsToMicroseconds(1u/*seconds*/)) , 0, 0, HeaterState::On};

        /*
            If heater is degraded unexpectedly we can poll and attempt corrective action every 2s
            and after 10 error counts we can take more severe action.
        */
        HeaterErrStruct_t _htrDegraded {(DelayTimer::secondsToMicroseconds(2u/*seconds*/)) , 0, 0, HeaterState::Degraded};

        /*
            If heater is shorted we can poll and attempt corrective action every 1s
            and after 10 error counts we can take more severe action.
        */
        HeaterErrStruct_t _htrShorted {(DelayTimer::secondsToMicroseconds(1u/*seconds*/)) , 0, 0, HeaterState::Shorted};

        /*
            If heater is in unexpected state we can poll and attempt corrective action every 1s
            and after 10 error counts we can take more severe action.
        */
        HeaterErrStruct_t _htrUnexpectedState {DelayTimer::secondsToMicroseconds(1u/*seconds*/) , 0, 0, HeaterState::Unknown};

        /*
            If heater has a broken interlock we should give the interlock time to recover but eventually
            we should terminate the roast. We should adopt the same polling frequency for this but terminate after maybe
            10 minutes.
        */
        HeaterErrStruct_t _htrInterlockTripped {DelayTimer::secondsToMicroseconds(10u/*seconds*/), 0, 0, HeaterState::InterlockTripped};
        
        void updateHeaterStatus();
        void checkHeaterStateValid(void);
        bool isHeaterTransitioningState(void);
        bool isInterlockTripped(void);
        void expectedHeaterOnStateActions(void);
        void expectedHeaterOffStateActions(void);
        /*  check if heater just transitioned to new state  */
        bool isHeaterEnteringState(void);
        void performVrmsMeasurement(void);
        void resetErrorCounts(void);
};

/*******************************************************************************
 * EXPORTED VARIABLES
*******************************************************************************/

/*******************************************************************************
 * GLOBAL FUNCTION PROTOTYPES
*******************************************************************************/


#endif // HEATER_HPP