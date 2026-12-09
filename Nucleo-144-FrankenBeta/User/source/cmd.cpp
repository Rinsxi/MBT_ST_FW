// ---------------------------------------------------------------------------
// cmd.cpp
//    
// Created: 8/27/2015
// ---------------------------------------------------------------------------

#include "cmd.h"
#include <stdio.h>   // for NULL
#include <string.h>  // for strlen
#include <array>     // for std::array
#include <utility>   // for std::index_sequence
#include "switch.h"
#include "tempSensor.h"
#include "hwPwm.h"
#include "kiosk.h"
#include "limiter.h"
#include "inletAdjust.h"

//#include "mallocstats.h"
//#include <iostream.h>


// declare/initialize static members
ParamSpecs*** Cmd::_specs = NULL;

const char * Cmd::moduleNameStr(int i) {
  switch(i) {
    case SERVO:           return "SERVO";
    case SWITCH:          return "SWT";
    case VOUT:            return "VOUT";
    case VFD:             return "VFD";
    case OPTO:            return "OPTO";
    case COMM:            return "COMM";
    case TEMP_SENSOR:     return "TMP";
    case ANALOG_SENSOR:   return "MV";
    case MISC:            return "MISC";
    case ROASTER:         return "BCP";
    case HEATER:          return "HTR";
    case MOTOR:           return "MOT";
    case SYS:             return "SYS";
    case BLU:             return "BLU";
    default:              return "UNKNOWN";
  }
} 

const char * Cmd::commandNameStr(int i) {
  switch(i) {
    case GET_STATUS:                     return "GS";
    case MOVE_ABSOLUTE:                  return "MA";
    case MOVE_RELATIVE:                  return "MR";
    case MOVE_INDEFINITELY:              return "MI";
    case MOVE_TO_SENSOR:                 return "MS";
    case STOP:                           return "STOP";
    case OFF:                            return "OFF";
    case OFFA:                           return "OFFA";
    case ON:                             return "ON";
    case ONA:                            return "ONA";
    case PWM:                            return "PWM";
    case DIRECTION:                      return "DIR";
    case GET_VALUE:                      return "VAL";
    case GET_ALL_VALUES:                 return "ALL";
    case ENABLE_CONTROLLER:              return "ENC";
    case RESET_CONTROLLER:               return "RST";
    case TEST_WRITE:                     return "TW";
    case TEST_READ:                      return "TR";
    case GET_FIRMWARE_VERSION:           return "FWV";
    case GET_FIRMWARE_GIT_HASH:          return "FWGH";
    case REPORT_HISTORY:                 return "HST";
    case GET_RS232_ERROR_COUNTS:         return "GRE";
    case RESET_RS232_ERROR_COUNTS:       return "RRE";
    case GET_ROAST_STATE:                return "GST";
    case SET_ROAST_STATE:                return "SST";
    case SET_ENABLE_B2B:                 return "SB2B";
    case GET_ENABLE_B2B:                 return "GB2B";
    case GET_HOPPER_STATUS:              return "GHS";
    case GET_HOPPER_BEAN_STATUS:         return "GHBS";
    case SET_HOPPER_BEAN_STATUS:         return "SHBS";
    case GET_BEAN_WT:                    return "GWT";
    case SET_BEAN_WT:                    return "SWT";
    case GET_PID_PARAMETERS:             return "GPID";
    case SET_PID_PARAMETERS:             return "SPID";
    case SET_PID_KP:                     return "SKP";
    case SET_PID_KD:                     return "SKD";
    case SET_PID_KI:                     return "SKI";
    case SET_PID_COEFFICIENTS:           return "SPCO";
    case GET_PID_COEFFICIENTS:           return "GPCO";
    case SET_EXP_PERR_MULT:              return "SXPM";
    case SET_EXP_FEED_FORWARD:           return "SXFF";
    case GET_HISTORY_SIZE:               return "GHSZ";
    case GET_HISTORY_RECORD:             return "GHR";
    case START_HISTORY:                  return "STH";
    case GET_ROAST_TICK:                 return "GRT";
    case GET_COOL_TIME_REMAINING:        return "GCTR";
    case GET_COOL_DURATION_S:            return "GCDS";
    case BEAN_LOAD_STATUS:               return "BLS";
    case BEAN_EXIT_STATUS_UNUSED:         return "BXS";
    case STOP_HISTORY:                   return "STPH";
    case GET_HEAT_TEMP:                  return "GTMP";
    case SET_HEAT_TEMP:                  return "STMP";
    case SET_FINAL_ROAST_TEMP:           return "SFRT";
    case SET_HEAT_MAX_TEMP:              return "SHMT";
    case GET_HEAT_MAX_TEMP:              return "GHMT";
    case GET_HEAT_TARGET_TEMP:           return "GHTT";
    case GET_HEAT_MAX_POWER:             return "GHMP";
    case SET_HEAT_MAX_POWER:             return "SHMP";
    case SET_HEAT_AC_POWER:              return "SHAP";
    case GET_HEAT_AC_POWER:              return "GHAP";
    case TOGGLE_HEATER_LOGS:             return "TGHL";
    case GET_HEAT_WAIT_S:                return "GHWS";
    case SET_HEAT_WAIT_S:                return "SHWS";
    case GET_ROAST_PROFILE:              return "GRP";
    case GET_ROAST_PROFILE_10X:          return "GRPX";
    case SET_ROAST_PROFILE:              return "SRP";
    case SET_ROAST_PROFILE_10X:          return "SRPX";
    case SET_ROAST_TEMP_CTL:             return "SRTC";
    case GET_ROAST_TEMP_CTL:             return "GRTC";
    case GET_ROAST_INFO:                 return "GRI";
    case SET_ROAST_SERVO_STATE:          return "SSS";
    case SET_ROAST_PREHEAT_COEFFICIENTS: return "SPHC";
    case GET_ROAST_MAIN_BLOWER_MAX:      return "GMBM";
    case SET_ROAST_MAIN_BLOWER_MAX:      return "SMBM";
    case GET_ROAST_SERVO_TEMP:           return "GRST";
    case SET_ROAST_ID:                   return "SRID";
    case GET_ROAST_ID:                   return "GRID";
    case SET_ROAST_INLET_ADJUST:         return "SRIA";
    case GET_ROAST_INLET_ADJUST:         return "GRIA";
    case ROAST_INLET_ADJUST_MODE_SET:    return "RIAM";
    case GET_CHAFF_STATUS:               return "GCS";
    case RAISE_CHAFF_ASSY:               return "RCA";
    case GET_ROAST_TEMP_SENSOR:          return "GRTS";
    case SET_ROAST_TEMP_SENSOR:          return "SRTS";
    case SET_ROAST_OPTIONS:              return "SRO";
    case SET_INDIVIDUAL_ROAST_OPTIONS:   return "SIRO";
    case GET_ROAST_OPTIONS:              return "GRO";
    case TEST:                           return "TEST";
    case ENABLE_MAIN_BLOWER_LOGS:        return "EML";
    case DISABLE_MAIN_BLOWER_LOGS:       return "DML";
    case TOGGLE_MAIN_BLOWER_LOGS:        return "TML";
    case TOGGLE_MB_MCT8329A_LOGS:        return "TMEL";
    case SET_TEST_MODE:                  return "STMD";
    case SET_INDIVIDUAL_TEST_MODE:       return "ITMD";
    case GET_TEST_MODE:                  return "GTMD";
    case GET_SERIAL_NUMBER:              return "GSN";
    case GET_ROASTER_NAME:               return "GRN";
    case SET_SERIAL_NUMBER:              return "SSN";
    case BEGIN_GENERIC_PREHEAT:          return "BGPH";
    case BEGIN_ROAST:                    return "BRST";
    case GET_API_VERSION:                return "GAV";
    case GET_HEAT_DUTY_CYCLE:            return "GHDC";
    case SET_HEAT_DUTY_CYCLE:            return "SHDC";
    case SET_HEAT_PID_CONTROL:           return "SHPC";
    case GET_LOG_LEVEL:                  return "GLL";
    case SET_LOG_LEVEL:                  return "SLL";
    case SET_ALTITUDE_FEET:              return "SAF";
    case GET_ALTITUDE_FEET:              return "GAF";
    case GET_ROAST_PROFILE_VALID:        return "GRPV";
    case GET_ROAST_PREHEAT_STATUS:       return "GRPS";
    case GET_ROAST_PREHEAT_TIME:         return "GRPT";
    case GET_PREHEAT_READY_STATUS:       return "GPRS";
    case GET_MOTOR_INFO:                 return "GMI";
    case GET_TC_STATS:                   return "GTCS";
    case GET_BUCKET_STATUS:              return "GBS";
    case GET_TRAY_STATUS:                return "GTS";
    case EMPTY_TRAY:                     return "ET";
    case BYPASS_STATUS:                  return "BYPS";
    case GET_BEAN_DROP_STATUS:           return "GBDS";
    case GET_THERMOCOUPLE_OFFSET_F:      return "GTOF";
    case SET_THERMOCOUPLE_OFFSET_F:      return "STOF";
    case GET_TC_MAX_ERRORS:              return "GTME";
    case SET_TC_MAX_ERRORS:              return "STME";
    case CLEAR_ALL_ALARM:                return "CAA";
    case CLEAR_FAILURE_ALARM:            return "CFA";
    case TEST_FAILURE_ALARM:             return "TFA";
    case SET_FAILURE_ALARM:              return "SFA";
    case RUN_BIST:                       return "BIST";
    case GET_TEST_RESULT:                return "GTR";
    case GET_ALARM_CONDITIONS:           return "GAC";
    case GET_ALARM_DATA:                 return "GAD";
    case SET_CONTACTOR:                  return "SCT";
    case GET_CONTACTOR:                  return "GCT";
    case GET_COOLER_BLOWER_STATUS:       return "GCBS";
    case GET_COOLER_BLOWER_RPM:          return "GCBR";
    case GET_PREHEAT_TIMEOUT_S:          return "GPTS";
    case SET_COOLER_BLOWER_FAST:         return "SCBF";
    case GET_COOLER_BLOWER_FAST:         return "GCBF";
    case SET_FLOW_REVERSAL_COMPENSATION: return "SFRC";
    case GET_FLOW_REVERSAL_COMPENSATION: return "GFRC";
    case SET_COOLING_TIME_SECONDS:       return "SCTS";
    case GET_COOLING_TIME_SECONDS:       return "GCTS";
    case SET_COOLING_AMBIENT_OFFSET:     return "SCAO";
    case GET_COOLING_AMBIENT_OFFSET:     return "GCAO";
    case SET_COOLING_FIXED_TARGET:       return "SCFT";
    case GET_COOLING_FIXED_TARGET:       return "GCFT";
    case SET_INPUT_VOLTAGE:              return "SIV";
    case GET_INPUT_VOLTAGE:              return "GIV";
    case RESET_ACVOLTAGE:                return "RAV";
    case CONFIGURE_STEPPERGATE:          return "CTPS";
    case SET_DRUMAG_TORQUE:              return "SDAT";
    case SET_DRUMAG_PARAMS:              return "SDAP";
    case SET_DRUMAG_PERIOD:              return "SDRP";
    case BLU_RESET:                      return "BRSTX";
    case BLU_GET_WEIGHT:                 return "GALWX";
    case BLU_LOAD_BEANS_INTO_HOPPER:     return "SALLX";
    case BLU_CHANGE_BEANS:               return "SALCX";
    case BLU_GET_VERSION:                return "GALVX";
    case BLU_TARE_SCALE:                 return "GALTX";
    case BLU_CALIBRATE_SCALE:            return "CALI";
    case BLU_PURGE_CHUTE:                return "SALPX";
    case BLU_STOP:                       return "SASSX";
    case BLU_EXIT_BEANS_FROM_TRAY:       return "SALXX";
    case BLU_SHAKE_TRAY:                 return "SALSH";
    case BLU_WAKE_TRAY_MOTOR:            return "WTM";
    case BLU_TRAY_OPEN:                  return "BTO";
    case BLU_TRAY_CLOSE:                 return "BTC";
    case BLU_GET_TRAY_STATUS:            return "BGTS";
    case BLU_GET_AUTOLOADER_PRSNT:       return "GALSX";
    case BLU_GET_COLLECTOR_PRSNT:        return "GALXX";
    case GET_TRAY_HOME_OFFSET:           return "GTHO";
    case SET_TRAY_HOME_OFFSET:           return "STHO";
    case READ_NVSTORE_REG:               return "RREG";
    case SEND_LOG_MESSAGE:               return "SLM";
    case SET_REG:                        return "SREG";
    case GET_REG:                        return "GREG";
    case SET_TEST_CHIP_FREEZE:           return "STCF";
    case SET_MANUFACTURING_DATE:         return "SMD";
    case GET_MANUFACTURING_DATE:         return "GMD";
    case LOG_ROASTER_OPTIONS:            return "LRO";
    case BLDC_ADDRESSES_RESET:           return "BAR";
    case GET_RESET_CAUSE:                return "GRC";
    case DISABLE_IWDG_SERVICE:           return "DWS";
    case INTERNAL_WATCHDOG_EVENT:        return "IWE";
    case GET_BOARD_REVISION:             return "GBR";
    case TOGGLE_PREHEAT_LOGGING:         return "TPL";
    case SET_HEATER_ON:                  return "SHON";
    case SET_HEATER_OFF:                 return "SHOF";
    case ENABLE_MPU:                     return "EMP";
    case GET_MPU_ENABLED_STATUS:         return "GMES";
    case TEST_MPU:                       return "TMPU";
    case DRUM_AGITATOR_INTERFACE:        return "DAI";
    case GET_LIMITER_MAX_DUTY_CYCLE:     return "GMDC";
    case GET_MOTOR_MIN_DUTY_CYCLE:       return "GMNDC";
    case SET_MOTOR_MIN_DUTY_CYCLE:       return "SMNDC";
    case GET_MOTOR_MAX_DUTY_CYCLE:       return "GMXDC";
    case SET_MOTOR_MAX_DUTY_CYCLE:       return "SMXDC";
    default:                             return "UNKNOWN";
  }
}


Cmd::Cmd() {
  this->clear();
  if (_specs == NULL) {
    this->generateParamSpecsTable();
  }
}

Token* Cmd::param(int paramNum) {
  // TODO -- at some point, this indexing functionality ought to be moved
  //   into the TokenList class
  Token* returnVal = nullptr;
  if (paramNum <= _lastParamRequested) {
    _params.resetIteratorTo(paramNum);
    returnVal = _params.next();
  } else {
    int steps = paramNum - _lastParamRequested;
    for (int i = 0; i < steps; i++) {
      returnVal = _params.next();
    }
  }
  _lastParamRequested = paramNum;
  return returnVal;
}

void Cmd::populate(TokenList tokenList) {
  // if the token list is incomplete (occurs if we ran out of tokens in the
  //   token pool -- i.e., ran out of memory), set error code
  if (tokenList.incomplete()) {
    _errorCode = CMD_OVERFLOW;
    return;
  }

  // start at beginning of token list
  tokenList.resetIteratorTo(0);
  Token* moduleNameToken = tokenList.next();
  Token* unitNumToken    = tokenList.next();
  Token* cmdNameToken    = tokenList.next();

  // module name
  if ((moduleNameToken == NULL) || moduleNameToken->overflowed()) {
    _errorCode = INVALID_MODULE;
    return;
  } else {
    _moduleName = this->lookupModuleName(moduleNameToken);
    if (_moduleName == UNKNOWN_MODULE) {
      _errorCode = INVALID_MODULE;
      return;
    }
  }

  // unit num
  if ((unitNumToken == NULL) || unitNumToken->overflowed() || 
      !unitNumToken->isInt()) {
    _errorCode = INVALID_UNIT_NUM;
    return;
  } else {
    _unitNum = unitNumToken->intValue();
  }

  // command name
  if ((cmdNameToken == NULL) || cmdNameToken->overflowed()) {
    _errorCode = INVALID_CMD_NAME;
    return;
  } else {
    _cmdName = this->lookupCommandName(cmdNameToken);
    if (_cmdName == UNKNOWN_CMD_NAME) {
      _errorCode = INVALID_CMD_NAME;
      return;
    }
  }

  // parameters
  _params = tokenList.subList(3);
  _errorCode = OK;
}

void Cmd::validate() {
  // if there is already a problem, validation is done
  if (_errorCode != OK) {
    return;
  }

  // look up specs for this command; a 'ParamSpecs' object contains multiple
  //   'ParamSpec' objects, one for each parameter of the command
  ParamSpecs* commandSpec = _specs[_moduleName][_cmdName];

  // if we find no specs for the command, it is not supported by the
  //   given module
  if (commandSpec == NULL) {
    _errorCode = INVALID_CMD_NAME;
    return;
  }

  // is unit num within range?
  int numUnits = 0;
  switch (_moduleName) {
    case SWITCH:
    {
      switch (_cmdName) 
      {
        case Cmd::CONFIGURE_STEPPERGATE:
        {
          numUnits = static_cast<int>(Kiosk::BeanSlideStepperGateUnit::NumUnits);
          break;
        }
        default:
        {
          //!TODO: this default should be 0, and any commands that need any should be added in 
          // above cases, but for the sake of not breaking existing commands, I'm leaving this as is
          numUnits = static_cast<int>(Kiosk::SW_UNITS_NUM);
        }
      }
      break;
    }
    case VOUT:           numUnits = HwPwm::NUM_PWM_OUTPUTS;
      break;
    case TEMP_SENSOR:    numUnits = TempSensor::SIZE_TEMP_ARRAY;
      break;
    case ANALOG_SENSOR:  numUnits = int(AnalogChannels::Num);
      break;
    case HEATER:         numUnits = PID::NUM_PIDS;
      break;
    case MOTOR:
    {
      switch (_cmdName)
      {
        case GET_MOTOR_INFO:
        {
          numUnits = static_cast<int>(Cmd::Motors::NUM_UNITS);
          break;
        }
        case DRUM_AGITATOR_INTERFACE:
        {
          numUnits = static_cast<int>(Cmd::DrumAgitatorInterface::NUM_OF_UNITS);
          break;
        }
        default:
        {
          numUnits = static_cast<int>(Cmd::Motors::NUM_UNITS);
          break;
        }
      }

      break;
    }
    case VFD:            
    case OPTO:
    case COMM:           
    case MISC:           
    case ROASTER:        
    case SYS:            
    case BLU:            numUnits = 1;
      break;
    default:             numUnits = 0;
      break;
  }
  if (_unitNum >= numUnits) {
    _errorCode = INVALID_UNIT_NUM;
    return;
  }

  // are params valid?
  if (commandSpec->isToolpath()) {
    // the 'set toolpath' cmd is a special case -- it has a variable number of
    //   parameters.  The first param is the number of X,Y points in the 
    //   toolpath. We apply the first 'paramSpec' to it.  The remaining params 
    //   are X or Y coordinates.  We apply the second 'paramSpec' to each of 
    //   these.
    // there should be two params specs, both of type int.
    if (commandSpec->numSpecs() != 2) {
      _errorCode = FW_INTERNAL_LOGIC_ERROR;
      return;
    }
    ParamSpec** paramSpec = commandSpec->specs();
    if ((paramSpec[0]->paramType() != ParamSpec::INT) ||
        (paramSpec[1]->paramType() != ParamSpec::INT)) {
      _errorCode = FW_INTERNAL_LOGIC_ERROR;
      return;
    }
    // there should be at least one param (the num of XY points)
    if (_params.length() == 0) {
      _errorCode = INVALID_NUM_PARAMS;
      return;
    }
    // it must be an int and must be in range
    Token*     numPointsParam = this->param(0);
    ParamSpec* numPointsSpec = paramSpec[0];
    if (numPointsParam->overflowed() || 
        !numPointsParam->isInt() || 
        (numPointsParam->intValue() < numPointsSpec->intMin()) ||
        (numPointsParam->intValue() > numPointsSpec->intMax())) {
      _errorCode       = INVALID_PARAM;
      _invalidParamNum = 0;
    }
    // the total num of params should be 2*n + 1, where n is number of XY points
    int numXYPoints = numPointsParam->intValue();
    int expectedNumParams = (2 * numXYPoints) + 1;
    if (_params.length() != expectedNumParams) {
      _errorCode = INVALID_NUM_PARAMS;
      return;
    }
    // check each of the X, Y points
    ParamSpec* spec = paramSpec[1];
    for (int i = 1; i < expectedNumParams; i++) {
      Token* param = this->param(i);
      if (param->overflowed() || 
          !param->isInt() || 
          (param->intValue() < spec->intMin()) ||
          (param->intValue() > spec->intMax())) {
        _errorCode       = INVALID_PARAM;
        _invalidParamNum = i;
        return;
      }
    }
  } else {   // normal case -- a command w/ a fixed number of params
    // do we have the correct number of params?
    int expectedNumParams = commandSpec->numSpecs();
    if (_params.length() != expectedNumParams) {
      _errorCode = INVALID_NUM_PARAMS;
      return;
    }
    // check the validity of each param (correct type and within range)
    ParamSpec** paramSpec = commandSpec->specs();
    for (int i = 0; i < expectedNumParams; i++) {
      ParamSpec* spec = paramSpec[i];
      Token* param = this->param(i);
      if (param->overflowed()) {  // had too many characters
        _errorCode       = INVALID_PARAM;
        _invalidParamNum = i;
      }
      switch (spec->paramType()) {
        case ParamSpec::INT:
          if (!param->isInt() || 
              (param->intValue() < spec->intMin()) ||
              (param->intValue() > spec->intMax())) {
            _errorCode       = INVALID_PARAM;
            _invalidParamNum = i;
            return;
          }
          break;
        case ParamSpec::FLOAT:
          if (!param->isFloat() || 
              (param->floatValue() < spec->floatMin()) ||
              (param->floatValue() > spec->floatMax())) {
            _errorCode       = INVALID_PARAM;
            _invalidParamNum = i;
            return;
          }
          break;
        case ParamSpec::STRING:
        default:
          break;
      }
    }
  }
}

 void Cmd::clear() {
  _moduleName   = UNKNOWN_MODULE;
  _unitNum      = -1;
  _cmdName      = UNKNOWN_CMD_NAME;
  _params.clear();
  _lastParamRequested = -1;
  _errorCode = INVALID_MODULE;
  _invalidParamNum = 0;
}

//
// private
//

Cmd::ModuleName Cmd::lookupModuleName(const Token* t) {
  const char* string = t->string();
  bool found = false;
  int i;
  for (i = 0; (!found && (i < NUM_MODULES)); i++) {
    found = (strcmp(string, moduleNameStr(i)) == 0);
  }
  ModuleName name = found ? (ModuleName)(i-1) : UNKNOWN_MODULE;
  return name;
}

Cmd::CmdName Cmd::lookupCommandName(const Token* t) {
  const char* string = t->string();
  bool found = false;
  int i;
  for (i = 0; (!found && (i < NUM_COMMAND_NAMES)); i++) {
    found = (strcmp(string, commandNameStr(i)) == 0);
  }
  CmdName name = found ? (CmdName)(i-1) : UNKNOWN_CMD_NAME;
  return name;
}


void Cmd::generateParamSpecsTable() {
  // allocate space for table; initialize all members to NULL
  _specs = new ParamSpecs**[NUM_MODULES];
  for (int i = 0; i < NUM_MODULES; i++) {
    _specs[i] = new ParamSpecs*[NUM_COMMAND_NAMES];
    for (int j = 0; j < NUM_COMMAND_NAMES; j++) {
      _specs[i][j] = NULL;
    }
  }
  ParamSpec** p;
  int sz;


  //
  //  outputs
  //
  _specs[SWITCH][GET_STATUS] = new ParamSpecs(0, NULL);
  _specs[SWITCH][OFF]        = new ParamSpecs(0, NULL);
  _specs[SWITCH][ON]         = new ParamSpecs(0, NULL);
  _specs[SWITCH][OFFA]       = new ParamSpecs(0, NULL);
  _specs[SWITCH][ONA]        = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 1, 20000);
  _specs[SWITCH][CONFIGURE_STEPPERGATE] = new ParamSpecs(sz, p); 
  
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000); // percent
  _specs[VOUT][PWM]          = new ParamSpecs(sz, p);
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1);    //0 forward, 1 reverse
  _specs[VOUT][DIRECTION]    = new ParamSpecs(sz, p);

  _specs[VFD][OFF]           = new ParamSpecs(0, NULL);
  _specs[VFD][ON]            = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000); // 0.1 Hz
  _specs[VFD][PWM]           = new ParamSpecs(sz, p);
  _specs[VFD][GET_HISTORY_SIZE] = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 100); // record num
  _specs[VFD][GET_ROAST_PROFILE] = new ParamSpecs(sz, p);
  sz = 3;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 100); // record num
  p[1] = new ParamSpec(ParamSpec::INT, 0, 1500); // time
  p[2] = new ParamSpec(ParamSpec::INT, 0, 1000);  // freq 0.1 Hz
  _specs[VFD][SET_ROAST_PROFILE] = new ParamSpecs(sz, p);

  //
  //  inputs
  //
  // _specs[OPTO][GET_VALUE]              = new ParamSpecs(0, NULL);
  _specs[OPTO][GET_ALL_VALUES]         = new ParamSpecs(0, NULL);
  _specs[TEMP_SENSOR][GET_VALUE]       = new ParamSpecs(0, NULL);
  _specs[ANALOG_SENSOR][GET_VALUE]     = new ParamSpecs(0, NULL);
  _specs[COMM][GET_ALL_VALUES]         = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, -225, 25);
  _specs[TEMP_SENSOR][SET_THERMOCOUPLE_OFFSET_F] = new ParamSpecs(sz, p);
  _specs[TEMP_SENSOR][GET_THERMOCOUPLE_OFFSET_F] = new ParamSpecs(0, NULL);

  //
  //  misc
  //
  _specs[MISC][ENABLE_CONTROLLER] = new ParamSpecs(0, NULL);
  _specs[MISC][RESET_CONTROLLER]  = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000);  // time delay (seconds)
  _specs[MISC][OFF]               = new ParamSpecs(sz, p); 
  _specs[MISC][GET_HISTORY_SIZE]     = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000000000); // record num
  _specs[MISC][GET_HISTORY_RECORD] = new ParamSpecs(sz, p); 
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0x80000000, 0x7FFFFFFF);  // test val
  _specs[MISC][TEST_WRITE]               = new ParamSpecs(sz, p); 
  _specs[MISC][TEST_READ]                = new ParamSpecs(0, NULL);
  _specs[MISC][GET_FIRMWARE_VERSION]     = new ParamSpecs(0, NULL);
  _specs[MISC][GET_FIRMWARE_GIT_HASH]    = new ParamSpecs(0, NULL);
  _specs[MISC][GET_RS232_ERROR_COUNTS]   = new ParamSpecs(0, NULL);
  _specs[MISC][RESET_RS232_ERROR_COUNTS] = new ParamSpecs(0, NULL);
  _specs[MISC][TEST]                     = new ParamSpecs(0, NULL);
  _specs[MISC][ENABLE_MAIN_BLOWER_LOGS]          = new ParamSpecs(0, NULL);
  _specs[MISC][DISABLE_MAIN_BLOWER_LOGS]          = new ParamSpecs(0, NULL);

  //
  //  roaster
  //
  _specs[ROASTER][GET_ROAST_STATE]    = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_ENABLE_B2B]     = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_HOPPER_STATUS]  = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_BEAN_DROP_STATUS]  = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_HOPPER_BEAN_STATUS]  = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_COOLER_BLOWER_STATUS]   = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_COOLER_BLOWER_RPM]      = new ParamSpecs(0, NULL);
  _specs[ROASTER][LOG_ROASTER_OPTIONS]    = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, Kiosk::ST_MAX_STATES-1); // state (enum)
  _specs[ROASTER][SET_ROAST_STATE] = new ParamSpecs(sz, p);
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1);
  _specs[ROASTER][SET_ENABLE_B2B]  = new ParamSpecs(sz, p);
  _specs[ROASTER][SET_HOPPER_BEAN_STATUS]  = new ParamSpecs(sz, p);
  _specs[ROASTER][SET_ROAST_SERVO_STATE] = new ParamSpecs(sz, p);  // +JME
  _specs[ROASTER][GET_HEAT_TEMP]   = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 600); // temp (oC)
  _specs[ROASTER][SET_HEAT_TEMP]   = new ParamSpecs(sz, p);
  _specs[ROASTER][SET_FINAL_ROAST_TEMP]   = new ParamSpecs(sz, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 15, 120); // seconds
  _specs[ROASTER][SET_HEAT_WAIT_S] = new ParamSpecs(sz, p);
  _specs[ROASTER][GET_HEAT_WAIT_S] = new ParamSpecs(0, NULL);

  _specs[ROASTER][BYPASS_STATUS] = new ParamSpecs(0, NULL);

  _specs[ROASTER][GET_BEAN_WT]     = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 100);  // weight (lbs * 10)
  _specs[ROASTER][SET_BEAN_WT]     = new ParamSpecs(sz, p);
  _specs[ROASTER][GET_HISTORY_SIZE] = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_ROAST_TICK] = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_COOL_TIME_REMAINING] = new ParamSpecs(0, NULL);
  _specs[ROASTER][BEAN_LOAD_STATUS] = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_ROAST_TEMP_CTL] = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_BUCKET_STATUS] = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_TRAY_STATUS] = new ParamSpecs(0, NULL);
  _specs[ROASTER][EMPTY_TRAY] = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 100); // record num
  _specs[ROASTER][GET_ROAST_PROFILE] = new ParamSpecs(sz, p);
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1);   // temp control
  _specs[ROASTER][SET_ROAST_TEMP_CTL] = new ParamSpecs(sz, p);
  _specs[ROASTER][RAISE_CHAFF_ASSY]   = new ParamSpecs(sz, p);
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 100); // record num
  _specs[ROASTER][GET_ROAST_PROFILE_10X] = new ParamSpecs(sz, p);
  sz = 3;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 100); // record num
  p[1] = new ParamSpec(ParamSpec::INT, 0, 1500); // time
  p[2] = new ParamSpec(ParamSpec::INT, 0, 1000); // temp
  _specs[ROASTER][SET_ROAST_PROFILE] = new ParamSpecs(sz, p);
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 100); // record num
  p[1] = new ParamSpec(ParamSpec::INT, 0, 1500); // time
  p[2] = new ParamSpec(ParamSpec::INT, 0, 10000); // temp x10
  _specs[ROASTER][SET_ROAST_PROFILE_10X] = new ParamSpecs(sz, p);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1); // 0:Drop, 1:Roast
  _specs[ROASTER][GET_ROAST_INFO]    = new ParamSpecs(sz, p);
  _specs[ROASTER][GET_VALUE]         = new ParamSpecs(0, NULL);

  _specs[ROASTER][BEGIN_GENERIC_PREHEAT]  = new ParamSpecs(0, NULL);
  _specs[ROASTER][BEGIN_ROAST]            = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_CHAFF_STATUS]       = new ParamSpecs(0, NULL);

  _specs[ROASTER][GET_ROAST_TEMP_SENSOR]  = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 7); // Limited to 8 TC's
  _specs[ROASTER][SET_ROAST_TEMP_SENSOR]  = new ParamSpecs(sz, p);

  _specs[ROASTER][GET_INPUT_VOLTAGE]  = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 240);
  _specs[ROASTER][SET_INPUT_VOLTAGE]  = new ParamSpecs(sz, p);
  _specs[ROASTER][RESET_ACVOLTAGE]    = new ParamSpecs(0, NULL);

  _specs[ROASTER][GET_BOARD_REVISION] = new ParamSpecs(0, NULL);
  _specs[ROASTER][TOGGLE_PREHEAT_LOGGING] = new ParamSpecs(0, NULL);

  //
  //  heater commands
  //
  _specs[HEATER][GET_PID_PARAMETERS]   = new ParamSpecs(0, NULL);
  sz = 3;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000000);    // kp
  p[1] = new ParamSpec(ParamSpec::INT, 0, 1000000);    // kd
  p[2] = new ParamSpec(ParamSpec::INT, 0, 1000000);    // ki
  _specs[HEATER][SET_PID_PARAMETERS] = new ParamSpecs(sz, p); 

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000000);    // kp
  _specs[HEATER][SET_PID_KP] = new ParamSpecs(sz,p);
  _specs[HEATER][SET_PID_KD] = new ParamSpecs(sz,p);
  _specs[HEATER][SET_PID_KI] = new ParamSpecs(sz,p);

  sz = 3;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000000);    // kp
  p[1] = new ParamSpec(ParamSpec::INT, 0, 1000000);    // ki
  p[2] = new ParamSpec(ParamSpec::INT, 0, 1000000);    // kd
  _specs[HEATER][SET_PID_COEFFICIENTS] = new ParamSpecs(sz, p);
  _specs[HEATER][GET_PID_COEFFICIENTS] = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000000);    // kPerrMult
  _specs[HEATER][SET_EXP_PERR_MULT] = new ParamSpecs(sz, p); 

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000000);    // kFeedForward
  _specs[HEATER][SET_EXP_FEED_FORWARD] = new ParamSpecs(sz, p); 

  _specs[HEATER][GET_HISTORY_SIZE]     = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000000000); // record num
  _specs[HEATER][GET_HISTORY_RECORD] = new ParamSpecs(sz, p);

  _specs[HEATER][GET_HEAT_TEMP]  = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000); // temp (oF)
  _specs[HEATER][SET_HEAT_TEMP]  = new ParamSpecs(sz, p);

  _specs[HEATER][GET_HEAT_MAX_POWER]         = new ParamSpecs(0, NULL);
  _specs[HEATER][GET_LIMITER_MAX_DUTY_CYCLE] = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000); // temp (oF)
  _specs[HEATER][SET_HEAT_MAX_POWER]  = new ParamSpecs(sz, p);
  _specs[HEATER][SET_HEAT_DUTY_CYCLE] = new ParamSpecs(sz, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1);
  _specs[HEATER][SET_HEAT_PID_CONTROL] = new ParamSpecs(sz, p);
  _specs[HEATER][SET_HEAT_AC_POWER]    = new ParamSpecs(sz, p);
  _specs[HEATER][GET_HEAT_AC_POWER]    = new ParamSpecs(0, NULL);
  _specs[HEATER][TOGGLE_HEATER_LOGS]    = new ParamSpecs(0, NULL);

  _specs[HEATER][GET_HEAT_DUTY_CYCLE]  = new ParamSpecs(0, NULL);
  _specs[HEATER][GET_HEAT_TARGET_TEMP]  = new ParamSpecs(0, NULL);
  sz = 1;
  _specs[HEATER][GET_HEAT_MAX_TEMP]  = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000); // temp (oF)
  _specs[HEATER][SET_HEAT_MAX_TEMP]  = new ParamSpecs(sz, p);

  sz = 2;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1);          // history type
  p[1] = new ParamSpec(ParamSpec::INT, 1, 1000000000); // freq divisor
  _specs[HEATER][START_HISTORY] = new ParamSpecs(sz, p); 
  _specs[HEATER][STOP_HISTORY]  = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1);
  _specs[HEATER][SET_CONTACTOR] = new ParamSpecs(sz, p);
  _specs[HEATER][GET_CONTACTOR] = new ParamSpecs(0, NULL);

  _specs[HEATER][SET_HEATER_ON] = new ParamSpecs(0, NULL);
  _specs[HEATER][SET_HEATER_OFF] = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  const size_t roastOptionsBits = 12; // should match RoasterOptions in options.h
  p[0] = new ParamSpec(ParamSpec::INT, 0, (1 << (roastOptionsBits + 1)) - 1);
  _specs[ROASTER][SET_ROAST_OPTIONS] = new ParamSpecs(sz, p);
  _specs[ROASTER][GET_ROAST_OPTIONS] = new ParamSpecs(0, NULL);

  sz = 2;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, (1 << (roastOptionsBits + 1)) - 1);
  p[1] = new ParamSpec(ParamSpec::INT, 0, 1);
  _specs[ROASTER][SET_INDIVIDUAL_ROAST_OPTIONS] = new ParamSpecs(sz, p);

  sz = 6;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, InletAdjust::NumModes - 1);   // modes
  p[1] = new ParamSpec(ParamSpec::INT, 0, 200); // drop delta Fkk
  p[2] = new ParamSpec(ParamSpec::INT, 0, 500); // seconds to rise
  p[3] = new ParamSpec(ParamSpec::INT, 0, 200); // rise delta F
  p[4] = new ParamSpec(ParamSpec::INT, 0, 0);   // RFU1
  p[5] = new ParamSpec(ParamSpec::INT, 0, 0);   // RFU1
  _specs[ROASTER][SET_ROAST_INLET_ADJUST] = new ParamSpecs(sz, p);
  _specs[ROASTER][GET_ROAST_INLET_ADJUST] = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, InletAdjust::NumModes - 1);   // modes
  _specs[ROASTER][ROAST_INLET_ADJUST_MODE_SET] = new ParamSpecs(sz, p);


  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 0x07fffffff);// Test mode bitmask
  _specs[MISC][SET_TEST_MODE] = new ParamSpecs(sz, p);
  _specs[MISC][GET_TEST_MODE] = new ParamSpecs(0, NULL);
  _specs[MISC][GET_SERIAL_NUMBER] = new ParamSpecs(0, NULL);
  _specs[MISC][GET_ROASTER_NAME] = new ParamSpecs(0, NULL);

  sz = 2;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 0x07fffffff); // Test mode bitmask
  p[1] = new ParamSpec(ParamSpec::INT, 0, 1); // Set or clear
  _specs[MISC][SET_INDIVIDUAL_TEST_MODE] = new ParamSpecs(sz, p);

  sz = 2;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, int(Config::numSeriesIDs));
  p[1] = new ParamSpec(ParamSpec::INT, 1, 99999 );
  _specs[MISC][SET_SERIAL_NUMBER] = new ParamSpecs(sz, p);

  sz = 2;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 10000);
  p[1] = new ParamSpec(ParamSpec::INT, 0, 10000);
  _specs[ROASTER][SET_ROAST_PREHEAT_COEFFICIENTS] = new ParamSpecs(sz, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 40, 60);
  _specs[ROASTER][SET_ROAST_MAIN_BLOWER_MAX] = new ParamSpecs(sz, p);
  _specs[ROASTER][GET_ROAST_MAIN_BLOWER_MAX] = new ParamSpecs(0, NULL);

  _specs[ROASTER][GET_ROAST_SERVO_TEMP] = new ParamSpecs(0, NULL);
  _specs[MISC][GET_API_VERSION]         = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1);
  _specs[MISC][SET_LOG_LEVEL] = new ParamSpecs(sz, p);
  _specs[MISC][GET_LOG_LEVEL] = new ParamSpecs(0, NULL);

  _specs[ROASTER][GET_ROAST_PROFILE_VALID] = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::STRING);
  _specs[ROASTER][SET_MANUFACTURING_DATE] = new ParamSpecs(sz, p);
  _specs[ROASTER][GET_MANUFACTURING_DATE] = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::STRING);
  _specs[ROASTER][SET_ROAST_ID] = new ParamSpecs(sz, p);
  _specs[ROASTER][GET_ROAST_ID] = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1);
  _specs[MISC][GET_TC_STATS]  = new ParamSpecs(sz, p);


  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 30000);
  _specs[MISC][SET_ALTITUDE_FEET] = new ParamSpecs(sz, p);
  _specs[MISC][GET_ALTITUDE_FEET] = new ParamSpecs(0, NULL);

  _specs[ROASTER][GET_ROAST_PREHEAT_STATUS]     = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_ROAST_PREHEAT_TIME]       = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_PREHEAT_TIMEOUT_S]        = new ParamSpecs(0, NULL);
  _specs[ROASTER][GET_PREHEAT_READY_STATUS]     = new ParamSpecs(0, NULL);

  _specs[MOTOR][GET_MOTOR_INFO]   = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000);
  _specs[MOTOR][SET_DRUMAG_TORQUE] = new ParamSpecs(sz, p);

  sz = 4;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 100);    // max power percent (0-100)
  p[1] = new ParamSpec(ParamSpec::INT, 0, 127);    // stall threshold (0-127)
  p[2] = new ParamSpec(ParamSpec::INT, 100, 65535); // TIM13 period (ticks, e.g. 6616=half-speed, 3308=normal)
  p[3] = new ParamSpec(ParamSpec::INT, 1, 256);    // microstep divisor (1,2,4,8,16,32,64,128,256)
  _specs[MOTOR][SET_DRUMAG_PARAMS] = new ParamSpecs(sz, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 100, 65535); // TIM13 period (ticks)
  _specs[MOTOR][SET_DRUMAG_PERIOD] = new ParamSpecs(sz, p);

  _specs[MISC][GET_COOL_DURATION_S] = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 50);
  _specs[MISC][SET_TC_MAX_ERRORS] = new ParamSpecs(sz, p);
  _specs[MISC][GET_TC_MAX_ERRORS] = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000);
  _specs[MISC][SET_COOLER_BLOWER_FAST] = new ParamSpecs(sz, p);
  _specs[MISC][GET_COOLER_BLOWER_FAST] = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000);
  _specs[MISC][SET_FLOW_REVERSAL_COMPENSATION] = new ParamSpecs(sz, p);
  _specs[MISC][GET_FLOW_REVERSAL_COMPENSATION] = new ParamSpecs(0, NULL);

  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000);
  _specs[MISC][SET_COOLING_TIME_SECONDS] = new ParamSpecs(sz, p);
  _specs[MISC][GET_COOLING_TIME_SECONDS] = new ParamSpecs(0, NULL);

  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000);
  _specs[MISC][SET_COOLING_AMBIENT_OFFSET] = new ParamSpecs(sz, p);
  _specs[MISC][GET_COOLING_AMBIENT_OFFSET] = new ParamSpecs(0, NULL);

  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000);
  _specs[MISC][SET_COOLING_FIXED_TARGET] = new ParamSpecs(sz, p);
  _specs[MISC][GET_COOLING_FIXED_TARGET] = new ParamSpecs(0, NULL);

  _specs[MISC][GET_RESET_CAUSE]           = new ParamSpecs(0, NULL);
  _specs[MISC][DISABLE_IWDG_SERVICE]      = new ParamSpecs(0, NULL);
  _specs[MISC][INTERNAL_WATCHDOG_EVENT]   = new ParamSpecs(0, NULL);


  _specs[SYS][CLEAR_ALL_ALARM]        = new ParamSpecs(0, NULL);
  _specs[SYS][GET_ALL_VALUES]         = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1); // Number of events
  _specs[SYS][GET_ALARM_CONDITIONS] = new ParamSpecs(sz, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, int(EventID::NumEvents) - 1); // Number of events
  _specs[SYS][GET_ALARM_DATA] = new ParamSpecs(sz, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, int(EventID::NumEvents) - 1); // Number of events
  _specs[SYS][CLEAR_FAILURE_ALARM] = new ParamSpecs(sz, p);
  _specs[SYS][TEST_FAILURE_ALARM] = new ParamSpecs(sz, p);

  sz = 2;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, int(EventID::NumEvents) - 1); // Number of events
  p[1] = new ParamSpec(ParamSpec::INT, int(MsgType::AST), int(MsgType::TEST)); // Range of msg Types
  _specs[SYS][SET_FAILURE_ALARM] = new ParamSpecs(sz, p);


  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, (int(Tests::NumTests) - 1) ); // Number of selfTests
  _specs[SYS][GET_TEST_RESULT] = new ParamSpecs(sz, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, int(Tests::FirstBIST), int(Tests::LastBIST)); // Number of selfTests
  _specs[SYS][RUN_BIST] = new ParamSpecs(sz, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, int(NvStore::NumNvRegActive)); // Number of active nvStore Registers
  _specs[SYS][READ_NVSTORE_REG] = new ParamSpecs(sz, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::STRING);
  _specs[SYS][SEND_LOG_MESSAGE] = new ParamSpecs(sz, p);

  _specs[SYS][ENABLE_MPU] = new ParamSpecs(0, NULL);
  _specs[SYS][GET_MPU_ENABLED_STATUS] = new ParamSpecs(0, NULL);
  _specs[SYS][TEST_MPU] = new ParamSpecs(0, NULL);

  _specs[BLU][BLU_RESET]                    = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_GET_WEIGHT]               = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_LOAD_BEANS_INTO_HOPPER]   = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_CHANGE_BEANS]             = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_GET_VERSION]              = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_TARE_SCALE]               = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_CALIBRATE_SCALE]          = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_PURGE_CHUTE]              = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_STOP]                     = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_EXIT_BEANS_FROM_TRAY]     = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_SHAKE_TRAY]               = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_WAKE_TRAY_MOTOR]          = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_TRAY_OPEN]                = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_TRAY_CLOSE]               = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_GET_TRAY_STATUS]          = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_GET_AUTOLOADER_PRSNT]     = new ParamSpecs(0, NULL);
  _specs[BLU][BLU_GET_COLLECTOR_PRSNT]      = new ParamSpecs(0, NULL);

  _specs[BLU][GET_TRAY_HOME_OFFSET]         = new ParamSpecs(0, NULL);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, -150, 150); // Home pos offset in steps
  _specs[BLU][SET_TRAY_HOME_OFFSET]         = new ParamSpecs(sz, p);

  sz = 4;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0x80, 0xec);     // Register address
  p[1] = new ParamSpec(ParamSpec::INT, 0, 31);          // MSB of sub register
  p[2] = new ParamSpec(ParamSpec::INT, 0, 31);          // LSB of sub register
  p[3] = new ParamSpec(ParamSpec::INT, 0, 0xffff);      // Write data
  _specs[MOTOR][SET_REG]                    = new ParamSpecs(sz, p);
  _specs[MOTOR][GET_REG]                    = new ParamSpecs(sz-1, p);

  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 100000);      // Number of update cycles to freeze register reads
  _specs[MOTOR][SET_TEST_CHIP_FREEZE]       = new ParamSpecs(sz, p);
  _specs[MOTOR][TOGGLE_MAIN_BLOWER_LOGS]    = new ParamSpecs(0, NULL);
  _specs[MOTOR][TOGGLE_MB_MCT8329A_LOGS]    = new ParamSpecs(0, NULL);


  /* add drum agitator interface */
  /* initialize the number of args for this interface */
  sz = 1;
  p = new ParamSpec*[sz];
  /* 
    for drum agitator interface, currently only one arg needed it is
    the stall threshold which is between 0 and 255.
  */
  p[0] = new ParamSpec(ParamSpec::INT, 0, UINT8_MAX);
  _specs[MOTOR][DRUM_AGITATOR_INTERFACE]    = new ParamSpecs(sz, p);

  _specs[MOTOR][GET_MOTOR_MIN_DUTY_CYCLE]   = new ParamSpecs(0, NULL);
  _specs[MOTOR][GET_MOTOR_MAX_DUTY_CYCLE]   = new ParamSpecs(0, NULL);
  sz = 1;
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000); // duty cycle percent * 10
  _specs[MOTOR][SET_MOTOR_MIN_DUTY_CYCLE]   = new ParamSpecs(sz, p);
  p = new ParamSpec*[sz];
  p[0] = new ParamSpec(ParamSpec::INT, 0, 1000); // duty cycle percent * 10
  _specs[MOTOR][SET_MOTOR_MAX_DUTY_CYCLE]   = new ParamSpecs(sz, p);
}


