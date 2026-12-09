// ---------------------------------------------------------------------------
// cmd.h
//    
// Description: Stores command information.
//
// Created: 8/28/2015
// ---------------------------------------------------------------------------

#pragma once

#include "token.h"
#include "tokenList.h"
#include "paramSpecs.h"
#include "config.h"
#include "analogChannel.h"


class Cmd {
public:
  enum ModuleName {
    SERVO,
    SWITCH,
    VOUT,
    VFD,
    OPTO,
    COMM,
    TEMP_SENSOR,
    ANALOG_SENSOR,
    MISC,
    ROASTER,
    HEATER,
    MOTOR,
    SYS,
    BLU,
    NUM_MODULES,
    UNKNOWN_MODULE
  };
  
  enum CmdName {
    GET_STATUS,
    MOVE_ABSOLUTE,
    MOVE_RELATIVE,
    MOVE_INDEFINITELY,
    MOVE_TO_SENSOR,
    STOP,
    OFF,
    OFFA,
    ON,
    ONA,
    PWM,
    DIRECTION,
    GET_VALUE,
    GET_ALL_VALUES,
    ENABLE_CONTROLLER,
    RESET_CONTROLLER,
    TEST_WRITE,
    TEST_READ,
    GET_FIRMWARE_VERSION,
    GET_FIRMWARE_GIT_HASH,
    REPORT_HISTORY,
    GET_RS232_ERROR_COUNTS,
    RESET_RS232_ERROR_COUNTS, 
    GET_ROAST_STATE,
    SET_ROAST_STATE,
    SET_ENABLE_B2B,
    GET_ENABLE_B2B,
    GET_HOPPER_STATUS,
    GET_HOPPER_BEAN_STATUS,
    SET_HOPPER_BEAN_STATUS,
    GET_BEAN_WT,
    SET_BEAN_WT,
    GET_PID_PARAMETERS,
    SET_PID_PARAMETERS,
    SET_PID_KP,
    SET_PID_KD,
    SET_PID_KI,
    SET_PID_COEFFICIENTS,
    GET_PID_COEFFICIENTS,
    SET_EXP_PERR_MULT,
    SET_EXP_FEED_FORWARD,
    GET_HISTORY_SIZE,
    GET_HISTORY_RECORD,
    START_HISTORY,
    GET_ROAST_TICK,
    GET_COOL_TIME_REMAINING,
    GET_COOL_DURATION_S,
    BEAN_LOAD_STATUS,
    BEAN_EXIT_STATUS_UNUSED,  // deprecated: bean exit removed
    STOP_HISTORY,
    GET_HEAT_TEMP,
    SET_HEAT_TEMP,
    SET_FINAL_ROAST_TEMP,
    SET_HEAT_MAX_TEMP,
    GET_HEAT_MAX_TEMP,
    GET_HEAT_TARGET_TEMP,
    GET_HEAT_MAX_POWER,
    SET_HEAT_MAX_POWER,
    SET_HEAT_AC_POWER,
    GET_HEAT_AC_POWER,
    TOGGLE_HEATER_LOGS,
    GET_HEAT_WAIT_S,
    SET_HEAT_WAIT_S,
    GET_ROAST_PROFILE,
    GET_ROAST_PROFILE_10X,
    SET_ROAST_PROFILE,
    SET_ROAST_PROFILE_10X,
    SET_ROAST_TEMP_CTL,
    GET_ROAST_TEMP_CTL,
    GET_ROAST_INFO,
    SET_ROAST_SERVO_STATE,  // +JME
    SET_ROAST_PREHEAT_COEFFICIENTS,
    GET_ROAST_MAIN_BLOWER_MAX,
    SET_ROAST_MAIN_BLOWER_MAX,
    GET_ROAST_SERVO_TEMP,
    SET_ROAST_ID,
    GET_ROAST_ID,
    SET_ROAST_INLET_ADJUST,
    GET_ROAST_INLET_ADJUST,
    ROAST_INLET_ADJUST_MODE_SET,
    GET_CHAFF_STATUS,
    RAISE_CHAFF_ASSY,
    GET_ROAST_TEMP_SENSOR,
    SET_ROAST_TEMP_SENSOR,
    SET_ROAST_OPTIONS,
    SET_INDIVIDUAL_ROAST_OPTIONS,
    GET_ROAST_OPTIONS,
    TEST,     // for temporary tests (functionality can change)
    ENABLE_MAIN_BLOWER_LOGS,
    DISABLE_MAIN_BLOWER_LOGS,
    TOGGLE_MAIN_BLOWER_LOGS,
    TOGGLE_MB_MCT8329A_LOGS,
    SET_TEST_MODE,
    SET_INDIVIDUAL_TEST_MODE,
    GET_TEST_MODE,
    GET_SERIAL_NUMBER,
    GET_ROASTER_NAME,
    SET_SERIAL_NUMBER,
    BEGIN_GENERIC_PREHEAT,
    BEGIN_ROAST,
    GET_API_VERSION,
    GET_HEAT_DUTY_CYCLE,
    SET_HEAT_DUTY_CYCLE,
    SET_HEAT_PID_CONTROL,
    GET_LOG_LEVEL,
    SET_LOG_LEVEL,
    SET_ALTITUDE_FEET,
    GET_ALTITUDE_FEET,
    GET_ROAST_PROFILE_VALID,
    GET_ROAST_PREHEAT_STATUS,
    GET_ROAST_PREHEAT_TIME,
    GET_PREHEAT_READY_STATUS,
    GET_MOTOR_INFO,
    GET_TC_STATS,
    GET_BUCKET_STATUS,
    GET_TRAY_STATUS,
    EMPTY_TRAY,
    BYPASS_STATUS,
    GET_BEAN_DROP_STATUS,
    GET_THERMOCOUPLE_OFFSET_F,
    SET_THERMOCOUPLE_OFFSET_F,
    GET_TC_MAX_ERRORS,
    SET_TC_MAX_ERRORS,
    CLEAR_ALL_ALARM,
    CLEAR_FAILURE_ALARM,
    TEST_FAILURE_ALARM,
    SET_FAILURE_ALARM,
    RUN_BIST,
    GET_TEST_RESULT,
    GET_ALARM_CONDITIONS,
    GET_ALARM_DATA,
    SET_CONTACTOR,
    GET_CONTACTOR,
    GET_COOLER_BLOWER_STATUS,
    GET_COOLER_BLOWER_RPM,
    GET_PREHEAT_TIMEOUT_S,
    SET_COOLER_BLOWER_FAST,
    GET_COOLER_BLOWER_FAST,
    SET_FLOW_REVERSAL_COMPENSATION,
    GET_FLOW_REVERSAL_COMPENSATION,
    SET_COOLING_TIME_SECONDS,
    GET_COOLING_TIME_SECONDS,
    SET_COOLING_AMBIENT_OFFSET,
    GET_COOLING_AMBIENT_OFFSET,
    SET_COOLING_FIXED_TARGET,
    GET_COOLING_FIXED_TARGET,
    SET_INPUT_VOLTAGE,
    GET_INPUT_VOLTAGE,
    RESET_ACVOLTAGE,
    CONFIGURE_STEPPERGATE,
    SET_DRUMAG_TORQUE,
    SET_DRUMAG_PARAMS,
    SET_DRUMAG_PERIOD,
    //BLU commands
    BLU_RESET,
    BLU_GET_WEIGHT,
    BLU_LOAD_BEANS_INTO_HOPPER,
    BLU_CHANGE_BEANS,
    BLU_GET_VERSION,
    BLU_TARE_SCALE,
    BLU_CALIBRATE_SCALE,
    BLU_PURGE_CHUTE,
    BLU_STOP,
    BLU_EXIT_BEANS_FROM_TRAY,
    BLU_SHAKE_TRAY,
    BLU_WAKE_TRAY_MOTOR,
    BLU_TRAY_OPEN,
    BLU_TRAY_CLOSE,
    BLU_GET_TRAY_STATUS,
    BLU_GET_AUTOLOADER_PRSNT,
    BLU_GET_COLLECTOR_PRSNT,
    GET_TRAY_HOME_OFFSET,
    SET_TRAY_HOME_OFFSET,
    READ_NVSTORE_REG,
    SEND_LOG_MESSAGE,
    SET_REG,
    GET_REG,
    SET_TEST_CHIP_FREEZE,
    SET_MANUFACTURING_DATE,
    GET_MANUFACTURING_DATE,
    LOG_ROASTER_OPTIONS,
    BLDC_ADDRESSES_RESET,
    GET_RESET_CAUSE,
    DISABLE_IWDG_SERVICE,
    INTERNAL_WATCHDOG_EVENT,
    GET_BOARD_REVISION,
    TOGGLE_PREHEAT_LOGGING,
    SET_HEATER_ON,
    SET_HEATER_OFF,
    ENABLE_MPU,
    GET_MPU_ENABLED_STATUS,
    TEST_MPU,

    GET_LIMITER_MAX_DUTY_CYCLE,

    GET_MOTOR_MIN_DUTY_CYCLE,
    SET_MOTOR_MIN_DUTY_CYCLE,
    GET_MOTOR_MAX_DUTY_CYCLE,
    SET_MOTOR_MAX_DUTY_CYCLE,
    DRUM_AGITATOR_INTERFACE,
    NUM_COMMAND_NAMES,
    UNKNOWN_CMD_NAME
  };
  enum Error {
    OK                         = 0,
    INVALID_MODULE             = 1,
    INVALID_UNIT_NUM           = 2,
    INVALID_CMD_NAME           = 3,
    INVALID_NUM_PARAMS         = 4,
    INVALID_PARAM              = 5,
    INCORRECT_CHECKSUM         = 6,
    CMD_OVERFLOW               = 7,  // insufficent memory to store commands
    CONTROLLER_DISABLED        = 8,
    MOTOR_BUSY                 = 9,
    MOTOR_HAS_NO_ENCODER       = 10,
    OPTO_ALREADY_IN_USE        = 11,
    SPARE_UNUSED_12            = 12,
    FW_INTERNAL_LOGIC_ERROR    = 13,
    CMD_NOT_YET_SUPPORTED      = 14,
    UNACHIEVABLE_MOVE_PARAMS   = 15,
    NOTIFICATION_SCHEDULE_FULL = 16, // too many timeouts or other notifications
    FLASH_WRITE_FAILURE        = 17,
    COMMAND_DISABLED           = 18,
    ROASTER_CRITICAL_FAILURE   = 19, //One of the roaster critical components has failed
    BIST_START_FAILED          = 20,
    COMMAND_BLOCKED_BY_STATUS  = 21,
    OPERATION_FAILED           = 22,
  };
   
  enum class Motors {
    MAIN_BLOWER,
    EXHAUST_BLOWER_ONE,
    EXHAUST_BLOWER_TWO,
    NUM_UNITS
  };

  enum class DrumAgitatorInterface : uint8_t
  {
    SET_SPEED_FAST,
    SET_SPEED_SLOW,
    SET_SPEED_SLOWER,
    SET_STALL_THRESHOLD,
    GET_STALL_THRESHOLD,
    SET_CURRENT_PERCENT,
    GET_CURRENT_PERCENT,
    NUM_OF_UNITS
  };

  Cmd();
  ~Cmd() {};

  // getters
  ModuleName moduleName() { return _moduleName; };
  int        unitNum() { return _unitNum; };
  CmdName    cmdName() { return _cmdName; };
  int        numParams() { return _params.length(); }
  Token*     param(int paramNum);
  Error      errorCode() { return _errorCode; };
  int        invalidParamNum() { return _invalidParamNum; };

  // setters
  void populate(TokenList tokenList);
  void validate();
  void clear();

  static const char * moduleNameStr(int i);
  static const char * commandNameStr(int i);

private:
  // constants
  static const int _kMaxModuleNameLen  = 6;
  static const int _kMaxCommandNameLen = 6;

  // components
  ModuleName _moduleName;
  int        _unitNum;
  CmdName    _cmdName;
  TokenList  _params;
  Error      _errorCode;
  int        _invalidParamNum;  // if there is an invalid param

  // state
  int        _lastParamRequested;

  // lookup tables
  // static char _moduleNameStr[NUM_MODULES][_kMaxModuleNameLen];  
  // static char _commandNameStr[NUM_COMMAND_NAMES][_kMaxCommandNameLen]; 

  
  static ParamSpecs*** _specs;   // 2D array of ParamSpecs pointers

  // private member functions
  ModuleName lookupModuleName(const Token* t);
  CmdName    lookupCommandName(const Token* t);
  void       generateLookupTables();
  void       generateParamSpecsTable();
};

