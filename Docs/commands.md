# Kiosk Command Reference

All commands pass through `Kiosk::executeCommand`. The wire format is:

```
<MODULE> <unit> <CMD> [param0] [param1] ...
```

---

## Module: SWITCH (`SWT`)

Control of discrete actuators and BLDC driver chip state.

### `GS` — GET_STATUS
Returns a status integer (always 0).
- **Returns:** `int` 0
- **Example:** `SWT 0 GS`

---

### `ON` — unit-dependent
Activate the specified unit. The unit number selects the target.

| Unit value | Constant | Description |
|---:|---|---|
| 3 | `BEAN_LOAD_UNIT` | Opens the bean load gate |
| 7 | `BEAN_DROP_OPEN_UNIT` | Opens the bean drop slide gate at fast speed |
| 8 | `BEAN_DROP_CLOSE_UNIT` | Closes the bean drop gate |
| 5 | `DRUM_AGITATOR_REV_UNIT` | Sets drum agitator to Forward direction |
| 9 | `MAIN_BLOWER_REV_UNIT` | Sets main blower to Reverse *(lab test only)* |
| 12 | `DRUM_AGITATOR_RESET` | Resets (chip_reset) the drum agitator DRV8711 driver |
| 13 | `MAIN_BLOWER_RESET` | Wakes main blower MCT8329A driver chip |
| 14 | `EXHAUST_BLOWER_RESET` | Wakes exhaust blower 1 MCT8329A driver chip |
| 16 | `EXHAUST_BLOWER_TWO_RESET` | Wakes exhaust blower 2 MCT8329A driver chip |
| 15 | `BLU_COOLING_TRAY_RESET` | Wakes the cooling tray stepper driver chip |
| 11 | `V24_MOTOR_UNIT` | Enables 24V bypass motor power |
| 17 | `COOLER_FAN1_UNIT` | Enables system cooling fan 1 |
| 18 | `COOLER_FAN2_UNIT` | Enables system cooling fan 2 |
| 19 | `COOLER_FAN3_UNIT` | Enables system cooling fan 3 |
| 20 | `COOLER_FAN4_UNIT` | Enables system cooling fan 4 |

- **Examples:**
  ```
  SWT 3 ON          # open bean load gate
  SWT 7 ON          # open bean drop slide (fast)
  SWT 13 ON         # wake main blower chip
  SWT 17 ON         # enable cooling fan 1
  ```

---

### `OFF` — unit-dependent
Deactivate the specified unit.

| Unit value | Constant | Description |
|---:|---|---|
| 3 | `BEAN_LOAD_UNIT` | Closes the bean load gate |
| 7 | `BEAN_DROP_OPEN_UNIT` | Closes the bean drop gate |
| 8 | `BEAN_DROP_CLOSE_UNIT` | Opens the bean drop gate |
| 5 | `DRUM_AGITATOR_REV_UNIT` | Sets drum agitator to Off |
| 9 | `MAIN_BLOWER_REV_UNIT` | Sets main blower back to Forward *(lab test only)* |
| 13 | `MAIN_BLOWER_RESET` | Puts main blower MCT8329A driver to sleep |
| 14 | `EXHAUST_BLOWER_RESET` | Puts exhaust blower 1 MCT8329A driver to sleep |
| 16 | `EXHAUST_BLOWER_TWO_RESET` | Puts exhaust blower 2 MCT8329A driver to sleep |
| 15 | `BLU_COOLING_TRAY_RESET` | Puts cooling tray stepper driver to sleep |
| 11 | `V24_MOTOR_UNIT` | Disables 24V bypass motor power |
| 17 | `COOLER_FAN1_UNIT` | Disables system cooling fan 1 |
| 18 | `COOLER_FAN2_UNIT` | Disables system cooling fan 2 |
| 19 | `COOLER_FAN3_UNIT` | Disables system cooling fan 3 |
| 20 | `COOLER_FAN4_UNIT` | Disables system cooling fan 4 |
| 21 | `BLDC_ADDRESSES_RESET` | Resets all BLDC driver I2C addresses to 0x60, then triggers a processor reset |

- **Examples:**
  ```
  SWT 3 OFF         # close bean load gate
  SWT 13 OFF        # sleep main blower chip
  SWT 21 OFF        # reset BLDC I2C addresses and reboot
  ```

---

### `STPS` — SET_STEPPERGATE_SPEED
Sets the speed of a stepper gate.

| Unit value | Constant | Description |
|---:|---|---|
| 7 | `BEAN_DROP_OPEN_UNIT` | Sets bean drop slide gate speed |

- **param[0]:** speed (int)
- **Example:** `SWT 7 STPS 500`

---

## Module: VOUT (`VOUT`)

PWM speed and direction control.

### `PWM` — unit-dependent
Set speed or position for the selected output.

| Unit value | Constant | Description |
|---:|---|---|
| 0 | `COOLER_BLOWER_ALT` | Sets secondary cooler blower speed |
| 1 | `COOLER_BLOWER` | Sets main cooler (exhaust) blower speed |
| 3 | `DRUM_AGITATOR` | Sets drum agitator motor speed |
| 8 | `BYPASS_MOTOR` | Commands bypass valve to a target position |
| 9 | `BYPASS_STEPPER` | Sets bypass stepper target position (scaled by microStepsPerStep) |

- **param[0]:** speed or position (int)
- **Examples:**
  ```
  VOUT 1 PWM 750    # set cooler blower to speed 750
  VOUT 3 PWM 400    # set drum agitator to speed 400
  VOUT 8 PWM 50     # move bypass to position 50
  ```

---

### `DIR` — DIRECTION
Sets the direction of the selected output.

| Unit value | Constant | Description |
|---:|---|---|
| 3 | `DRUM_AGITATOR` | Sets drum agitator direction |

- **param[0]:** 0 = Forward, non-0 = Reverse
- **Examples:**
  ```
  VOUT 3 DIR 0      # drum agitator forward
  VOUT 3 DIR 1      # drum agitator reverse
  ```

---

## Module: VFD (`VFD`)

Main blower variable-frequency drive control. Unit is always `0`.

### `ON`
Turns the main blower on.
- **Example:** `VFD 0 ON`

### `OFF`
Turns the main blower off.
- **Example:** `VFD 0 OFF`

### `PWM`
Sets main blower speed.
- **param[0]:** speed (int)
- **Example:** `VFD 0 PWM 600`

---

## Module: OPTO (`OPTO`)

Optical sensor readings. Unit is always `0`.

### `ALL` — GET_ALL_VALUES
Returns presence/status of all sensors as a formatted string.
- **Returns:** `"Tp:<0|1>,Bp:<0|1>,Cp:<0|1>,Cc:<int>"` (tray, bucket, chaff can, cooling tray sensor)
- **Example:** `OPTO 0 ALL`

---

## Module: COMM (`COMM`)

Communication diagnostics. Unit is always `0`.

### `ALL` — GET_ALL_VALUES
Returns an empty comm status string.
- **Example:** `COMM 0 ALL`

---

## Module: TEMP_SENSOR (`TMP`)

Thermocouple sensor access. `unit` selects the sensor by `TempSensor::Name` integer.

| Unit value | Sensor |
|---:|---|
| 0 | `TEMP_INLET` |
| 1 | `TEMP_FRONT_BEAN_PROBE` |
| 2 | `TEMP_BYPASS_EXIT` |
| 3 | `TEMP_HEATER_OUT` |
| 4 | `TEMP_BLWR_INLT` |
| 6 | `TEMP_DRUM_SKIN_BOTTOM` |
| 7 | `TEMP_DRUM_REAR` |
| 11 | `TEMP_BEAN_COOLER` |

### `VAL` — GET_VALUE
Returns the current temperature reading for the selected sensor.
- **Returns:** `int` temperature × 2, `uint32_t` timestamp
- **Example:** `TMP 1 VAL` *(read front bean probe)*

### `GTOF` — GET_THERMOCOUPLE_OFFSET_F
Returns the calibration offset stored in NV for the selected thermocouple.
- **Returns:** `int` offset in °F
- **Example:** `TMP 3 GTOF` *(get heater-out TC offset)*

### `STOF` — SET_THERMOCOUPLE_OFFSET_F
Saves a calibration offset for the selected thermocouple to NV flash.
- **param[0]:** offset in °F (int)
- **Example:** `TMP 3 STOF 5` *(set heater-out TC offset to +5°F)*

---

## Module: ANALOG_SENSOR (`MV`)

Analog channel readings. `unit` selects the channel index.

### `VAL` — GET_VALUE
Reads the selected analog channel and converts to millivolts.
- **Returns:** string `"<value>mV"` (e.g. `"120mV"`)
- **Example:** `MV 0 VAL`

---

## Module: MISC (`MISC`)

Miscellaneous system controls. Unit is always `0` unless noted.

### `ENC` — ENABLE_CONTROLLER
Enables command processing (clears the controller-disabled gate).
- **Example:** `MISC 0 ENC`

### `RST` — RESET_CONTROLLER
Schedules a processor reset.
- **Example:** `MISC 0 RST`

### `OFF`
Schedules a system shutdown after a configurable delay.
- **param[0]:** shutdown delay in seconds (int)
- **Example:** `MISC 0 OFF 5` *(shutdown after 5 s)*

### `GHSZ` — GET_HISTORY_SIZE
Returns the number of records in the interrupt log.
- **Returns:** `int` size
- **Example:** `MISC 0 GHSZ`

### `GHR` — GET_HISTORY_RECORD
Returns one interrupt log record.
- **param[0]:** record index (int)
- **Returns:** `int` time_us, `int` interrupt source, `int` event
- **Example:** `MISC 0 GHR 0`

### `TW` — TEST_WRITE
Writes a value to the internal test register.
- **param[0]:** value (int)
- **Example:** `MISC 0 TW 42`

### `TR` — TEST_READ
Reads the internal test register value.
- **Returns:** `int` test value
- **Example:** `MISC 0 TR`

### `FWV` — GET_FIRMWARE_VERSION
Returns the firmware version string.
- **Returns:** string version
- **Example:** `MISC 0 FWV`

### `FWGH` — GET_FIRMWARE_GIT_HASH
Returns the firmware git hash, protocol version, and API version.
- **Returns:** string git hash, string protocol version, string API version
- **Example:** `MISC 0 FWGH`

### `GRE` — GET_RS232_ERROR_COUNTS
Returns per-type RS-232 error counters.
- **Returns:** `int` parity, `int` noise, `int` frame, `int` overrun, `int` unknown
- **Example:** `MISC 0 GRE`

### `RRE` — RESET_RS232_ERROR_COUNTS
Clears all RS-232 error counters.
- **Example:** `MISC 0 RRE`

### `TEST`
Prints debug information (roast state, blower event masks) to the system monitor log.
- **Example:** `MISC 0 TEST`

### `GTMD` — GET_TEST_MODE
Returns the current test mode bitmask.
- **Returns:** `int` test mode bitmask
- **Example:** `MISC 0 GTMD`

### `STMD` — SET_TEST_MODE
Replaces the entire test mode bitmask.
- **param[0]:** new test mode bitmask (int)
- **Example:** `MISC 0 STMD 0` *(clear all test modes)*

### `ITMD` — SET_INDIVIDUAL_TEST_MODE
Sets or clears a single bit in the test mode bitmask.
- **param[0]:** bit mask for the target bit (int)
- **param[1]:** 1 = set the bit, 0 = clear the bit
- **Example:** `MISC 0 ITMD 4 1` *(set bit 2)*

### `GSN` — GET_SERIAL_NUMBER
Returns the device serial number string.
- **Returns:** string serial number
- **Example:** `MISC 0 GSN`

### `SSN` — SET_SERIAL_NUMBER
Writes the serial number to flash.
- **param[0]:** series (int, maps to `Config::SERIES`)
- **param[1]:** serial number (int)
- **Example:** `MISC 0 SSN 2 1042`

### `GRN` — GET_ROASTER_NAME
Returns the roaster model string.
- **Returns:** string model name
- **Example:** `MISC 0 GRN`

### `GAV` — GET_API_VERSION
Returns the roaster API version integer.
- **Returns:** `int` API version
- **Example:** `MISC 0 GAV`

### `SLL` — SET_LOG_LEVEL
Sets the kiosk log level.
- **param[0]:** log level (int, 0 = NORMAL, 1 = SUPPRESS_ROAST_CURVE)
- **Example:** `MISC 0 SLL 0`

### `GLL` — GET_LOG_LEVEL
Returns the current log level.
- **Returns:** `int` log level
- **Example:** `MISC 0 GLL`

### `SAF` — SET_ALTITUDE_FEET
Saves altitude to NV flash and recalculates max VFD frequencies.
- **param[0]:** altitude in feet (int)
- **Example:** `MISC 0 SAF 5280` *(Denver, CO)*

### `GAF` — GET_ALTITUDE_FEET
Returns the stored altitude.
- **Returns:** `int` altitude in feet
- **Example:** `MISC 0 GAF`

### `GTCS` — GET_TC_STATS
Logs thermocouple retry statistics to the system monitor.
- **param[0]:** 1 = clear counters after logging, 0 = log only
- **Example:** `MISC 0 GTCS 1`

### `GTME` — GET_TC_MAX_ERRORS
Returns the maximum allowed consecutive TC read errors stored in NV.
- **Returns:** `int` max errors
- **Example:** `MISC 0 GTME`

### `STME` — SET_TC_MAX_ERRORS
Saves the maximum allowed consecutive TC errors to NV flash.
- **param[0]:** max consecutive errors (int)
- **Example:** `MISC 0 STME 10`

### `GCBF` — GET_COOLER_BLOWER_FAST
Returns the fast-mode cooler blower PWM value from NV.
- **Returns:** `int` PWM value
- **Example:** `MISC 0 GCBF`

### `SCBF` — SET_COOLER_BLOWER_FAST
Saves the fast-mode cooler blower PWM value to NV flash.
- **param[0]:** PWM speed (int)
- **Example:** `MISC 0 SCBF 900`

### `GFRC` — GET_FLOW_REVERSAL_COMPENSATION
Returns the inlet flow reversal compensation cooler blower speed (0 = disabled).
- **Returns:** `int` PWM speed
- **Example:** `MISC 0 GFRC`

### `SFRC` — SET_FLOW_REVERSAL_COMPENSATION
Saves the inlet flow reversal compensation speed to NV flash (0 disables it).
- **param[0]:** PWM speed (int)
- **Example:** `MISC 0 SFRC 300`

### `GCTS` — GET_COOLING_TIME_SECONDS
Returns the user-configured fixed cooling time from NV.
- **Returns:** `int` seconds
- **Example:** `MISC 0 GCTS`

### `SCTS` — SET_COOLING_TIME_SECONDS
Saves a fixed cooling time to NV flash (0 = use default).
- **param[0]:** seconds (int)
- **Example:** `MISC 0 SCTS 180`

### `GCAO` — GET_COOLING_AMBIENT_OFFSET
Returns the cooling target temperature ambient offset from NV.
- **Returns:** `int` offset in °F
- **Example:** `MISC 0 GCAO`

### `SCAO` — SET_COOLING_AMBIENT_OFFSET
Saves the cooling ambient temperature offset to NV flash (0 = default).
- **param[0]:** offset in °F (int)
- **Example:** `MISC 0 SCAO 10`

### `GCFT` — GET_COOLING_FIXED_TARGET
Returns the fixed cooling target temperature from NV.
- **Returns:** `int` temperature in °F
- **Example:** `MISC 0 GCFT`

### `SCFT` — SET_COOLING_FIXED_TARGET
Saves a fixed cooling target temperature to NV flash (0 = default).
- **param[0]:** temperature in °F (int)
- **Example:** `MISC 0 SCFT 110`

### `GCDS` — GET_COOL_DURATION_S
*(Legacy API)* Returns the stored cool duration from NV.
- **Returns:** `int` seconds
- **Example:** `MISC 0 GCDS`

### `GRC` — GET_RESET_CAUSE
Returns the RCC CSR register value captured at boot (encodes the reset source).
- **Returns:** string `"0x<hex>"`
- **Example:** `MISC 0 GRC`

### `IWE` — INTERNAL_WATCHDOG_EVENT
Returns whether the last reset was triggered by the internal watchdog.
- **Returns:** `int` 1 = IWDG caused last reset, 0 = it did not
- **Example:** `MISC 0 IWE`

### `DWS` — DISABLE_IWDG_SERVICE
Stops the main loop from servicing the IWDG watchdog. The processor will reset after the watchdog timeout. Use with caution.
- **Example:** `MISC 0 DWS`

### `EML` — ENABLE_MAIN_BLOWER_LOGS
Forces main blower MCT8329A register logging on.
- **Example:** `MISC 0 EML`

### `DML` — DISABLE_MAIN_BLOWER_LOGS
Turns off main blower MCT8329A register logging.
- **Example:** `MISC 0 DML`

---

## Module: MOTOR (`MOT`)

BLDC and stepper motor diagnostics and configuration.

| Unit value | Motor |
|---:|---|
| 0 | `MAIN_BLOWER` |
| 1 | `EXHAUST_BLOWER_ONE` |
| 2 | `EXHAUST_BLOWER_TWO` |

### `GMI` — GET_MOTOR_INFO
Returns the measured electrical speed of the selected motor.
- **Returns:** `int` speed in Hz
- **Examples:**
  ```
  MOT 0 GMI     # main blower speed
  MOT 1 GMI     # exhaust blower 1 speed
  MOT 2 GMI     # exhaust blower 2 speed
  ```

### `SDAT` — SET_DRUMAG_TORQUE
Sets the drum agitator stepper current limit as a percentage.
- **param[0]:** percent × 10 (int, e.g. `150` = 15.0%)
- **Example:** `MOT 0 SDAT 150`

### `SDAP` — SET_DRUMAG_PARAMS
Sets all drum agitator motor parameters at once.
- **param[0]:** max current percent (uint16)
- **param[1]:** stall threshold (uint8)
- **param[2]:** step period in µs (uint32)
- **param[3]:** microstep divisor (uint16)
- **Example:** `MOT 0 SDAP 15 0 4500 16` *(defaults)*

### `SDRP` — SET_DRUMAG_PERIOD
Sets the drum agitator target step period.
- **param[0]:** period in µs (uint32)
- **Example:** `MOT 0 SDRP 4500`

### `GREG` — GET_REG
Reads a bit-field from an MCT8329A register for the selected motor.
- **param[0]:** register address (int)
- **param[1]:** MSB of the bit-field (int)
- **param[2]:** LSB of the bit-field (int)
- **Returns:** `int` bit-field value
- **Example:** `MOT 0 GREG 1 7 0` *(read all 8 bits of register 1 on main blower)*

### `SREG` — SET_REG
Writes a bit-field in an MCT8329A register for the selected motor.
- **param[0]:** register address (int)
- **param[1]:** MSB of the bit-field (int)
- **param[2]:** LSB of the bit-field (int)
- **param[3]:** value to write into the bit-field (int)
- **Example:** `MOT 0 SREG 1 7 0 255` *(write 0xFF to all 8 bits of register 1)*

### `STCF` — SET_TEST_CHIP_FREEZE
*(Only available when `MCT8329_TEST_MODE_ENABLED` is defined)* Injects a forced chip-freeze to test fault recovery.
- **param[0]:** freeze count (uint32)
- **Example:** `MOT 0 STCF 40`

### `TML` — TOGGLE_MAIN_BLOWER_LOGS
Toggles verbose main blower logging on/off.
- **Returns:** `int` 1 = now enabled, 0 = now disabled
- **Example:** `MOT 0 TML`

### `TMEL` — TOGGLE_MB_MCT8329A_LOGS
Toggles extra MCT8329A register logging for the main blower on/off.
- **Returns:** `int` 1 = now enabled, 0 = now disabled
- **Example:** `MOT 0 TMEL`

### `GMNDC` — GET_MOTOR_MIN_DUTY_CYCLE
Returns the minimum duty cycle (speed floor) for the selected BLDC motor.
- **Returns:** `int` minimum speed percent × 10 (e.g. `150` = 15.0%)
- **Examples:**
  ```
  MOT 0 GMNDC     # main blower min duty cycle
  MOT 1 GMNDC     # exhaust blower 1 min duty cycle
  MOT 2 GMNDC     # exhaust blower 2 min duty cycle
  ```

### `SMNDC` — SET_MOTOR_MIN_DUTY_CYCLE
Sets the minimum duty cycle (speed floor) for the selected BLDC motor.
- **param[0]:** minimum speed percent × 10 (uint32, e.g. `150` = 15.0%)
- **Examples:**
  ```
  MOT 0 SMNDC 150     # set main blower min to 15.0%
  MOT 1 SMNDC 100     # set exhaust blower 1 min to 10.0%
  ```

### `GMXDC` — GET_MOTOR_MAX_DUTY_CYCLE
Returns the maximum duty cycle (speed ceiling) for the selected BLDC motor.
- **Returns:** `int` maximum speed percent × 10 (e.g. `1000` = 100.0%)
- **Examples:**
  ```
  MOT 0 GMXDC     # main blower max duty cycle
  MOT 1 GMXDC     # exhaust blower 1 max duty cycle
  MOT 2 GMXDC     # exhaust blower 2 max duty cycle
  ```

### `SMXDC` — SET_MOTOR_MAX_DUTY_CYCLE
Sets the maximum duty cycle (speed ceiling) for the selected BLDC motor.
- **param[0]:** maximum speed percent × 10 (uint32, e.g. `1000` = 100.0%)
- **Examples:**
  ```
  MOT 0 SMXDC 1000    # set main blower max to 100.0%
  MOT 1 SMXDC 900     # set exhaust blower 1 max to 90.0%
  ```

---

## Module: SYS (`SYS`)

System-level diagnostics, alarms, and self-test. Unit is always `0`.

### `SLM` — SEND_LOG_MESSAGE
Prints a string to the system monitor log.
- **param[0]:** message string
- **Example:** `SYS 0 SLM "test message"`

### `RREG` — READ_NVSTORE_REG
Reads an arbitrary NV store register by index.
- **param[0]:** register number (int)
- **Returns:** `int` stored value
- **Example:** `SYS 0 RREG 5`

### `ALL` — GET_ALL_VALUES
Returns a quick snapshot of system state.
- **Returns:** `int` current state, `int` isReady (1 if `ST_READY`), `int` hopper bean status
- **Example:** `SYS 0 ALL`

### `CAA` — CLEAR_ALL_ALARM
Clears every alarm event unconditionally.
- **Example:** `SYS 0 CAA`

### `CFA` — CLEAR_FAILURE_ALARM
Clears a specific alarm event unconditionally.
- **param[0]:** EventID integer
- **Example:** `SYS 0 CFA 3`

### `TFA` — TEST_FAILURE_ALARM
Forces a specific alarm into its failure state (passes are ignored after this call).
- **param[0]:** EventID integer
- **Example:** `SYS 0 TFA 3`

### `SFA` — SET_FAILURE_ALARM
Forces a specific alarm into failure state using a given message type.
- **param[0]:** EventID integer
- **param[1]:** MsgType integer
- **Example:** `SYS 0 SFA 3 1`

### `GAC` — GET_ALARM_CONDITIONS
Returns the alarm condition array for all events.
- **param[0]:** 0 = all severities, 1 = critical only
- **Returns:** array of `int` values, one per `EventID`
- **Example:** `SYS 0 GAC 0`

### `GAD` — GET_ALARM_DATA
Returns detailed information about a single alarm.
- **param[0]:** EventID integer
- **Returns:** `int` isSet, string tag, string verbose message, string level, string severity hex
- **Example:** `SYS 0 GAD 3`

### `BIST` — RUN_BIST
Starts a Built-In Self Test.
- **param[0]:** test ID (int)
- **Example:** `SYS 0 BIST 1`

### `GTR` — GET_TEST_RESULT
Returns the current status of a BIST (poll after `BIST`).
- **param[0]:** test ID (int)
- **Returns:** `int` status (0 = Passed, 1 = Failed, 2 = Pending), string status label, then one string tag per failed sub-test
- **Example:** `SYS 0 GTR 1`

### `EMP` — ENABLE_MPU
Enables the ARM Memory Protection Unit.
- **Example:** `SYS 0 EMP`

### `GMES` — GET_MPU_ENABLED_STATUS
Returns whether the MPU is currently enabled.
- **Returns:** `int` 1 = enabled, 0 = disabled
- **Example:** `SYS 0 GMES`

### `TMPU` — TEST_MPU
*(Only available when `ENABLE_MPU_TEST` is defined)* Triggers an intentional MPU fault to verify protection is active.
- **Example:** `SYS 0 TMPU`

---

## Module: ROASTER (`BCP`)

Roast process control and status. Unit is always `0`.

State values for `E_States`:

| Value | State |
|---:|---|
| 0 | Reset |
| 1 | Init |
| 3 | Ready |
| 4 | Preheat |
| 5 | Roast |
| 6 | Cool |
| 9 | Standby |
| 10 | Purge |

### `GST` — GET_ROAST_STATE
Returns the current kiosk state machine state.
- **Returns:** `int` state
- **Example:** `BCP 0 GST`

### `GHS` — GET_HOPPER_STATUS
Returns whether the bean hopper is physically present.
- **Returns:** `int` 1 = present, 0 = absent
- **Example:** `BCP 0 GHS`

### `GBDS` — GET_BEAN_DROP_STATUS
Returns the current status of the bean drop gate.
- **Returns:** `int` BeanGate status
- **Example:** `BCP 0 GBDS`

### `GHBS` — GET_HOPPER_BEAN_STATUS
Returns whether beans are confirmed present in the hopper.
- **Returns:** `int` 0 = empty/unknown, 1 = confirmed
- **Example:** `BCP 0 GHBS`

### `SHBS` — SET_HOPPER_BEAN_STATUS
Manually sets or clears the "beans confirmed in hopper" flag.
- **param[0]:** 1 = beans confirmed, 0 = clear
- **Example:** `BCP 0 SHBS 1`

### `BYPS` — BYPASS_STATUS
*(Control board only)* Returns bypass valve state.
- **Returns:** `int` target, `int` position, `int` decoder value
- **Example:** `BCP 0 BYPS`

### `GCBS` — GET_COOLER_BLOWER_STATUS
Returns whether the cooler blower motor is reporting healthy.
- **Returns:** `int` 1 = healthy, 0 = fault
- **Example:** `BCP 0 GCBS`

### `GCBR` — GET_COOLER_BLOWER_RPM
Returns the cooler blower speed.
- **Returns:** `int` RPM (rounded)
- **Example:** `BCP 0 GCBR`

### `SSS` — SET_ROAST_SERVO_STATE
Switches the auto-control mode.
- **param[0]:** 1 = AUTO, 2 = MANUAL_ROAST
- **Examples:**
  ```
  BCP 0 SSS 1     # auto mode
  BCP 0 SSS 2     # manual roast mode
  ```

### `SST` — SET_ROAST_STATE
Forces a state machine transition.
- **param[0]:** target state (int, see state table above)
- **Example:** `BCP 0 SST 4` *(go to Preheat; heater starts without a roast profile)*

Preheat (`SST 4`) turns the heater on immediately using the default preheat target (350 °F drum / constant inlet target). A roast profile is not required to start heating. If no profile is present, preheat times out after 80 minutes and shuts the heater down. Uploading a profile later still allows the roast to start once roast-ready conditions are met.

### `BRST` — BEGIN_ROAST
Starts the normal roast flow by transitioning to Preheat.
- **Example:** `BCP 0 BRST`

### `BGPH` — BEGIN_GENERIC_PREHEAT
Starts a generic preheat (no roast curve required). The heater turns on immediately. Generic preheat does not auto-start a roast and times out after 80 minutes.
- **Example:** `BCP 0 BGPH`

### `GTMP` — GET_HEAT_TEMP
Returns the current preheat target temperature.
- **Returns:** `int` temperature in °C (rounded)
- **Example:** `BCP 0 GTMP`

### `STMP` — SET_HEAT_TEMP
Sets the preheat target temperature.
- **param[0]:** temperature in °C (int)
- **Example:** `BCP 0 STMP 200` *(set preheat target to 200°C)*

### `SFRT` — SET_FINAL_ROAST_TEMP
Sets the roast termination temperature and updates the roast limiter.
- **param[0]:** temperature in °C (int)
- **Example:** `BCP 0 SFRT 220`

### `SHWS` — SET_HEAT_WAIT_S
Sets the number of seconds to wait at preheat setpoint before declaring ready.
- **param[0]:** seconds (int)
- **Example:** `BCP 0 SHWS 60`

### `GHWS` — GET_HEAT_WAIT_S
Returns the preheat ramp wait seconds.
- **Returns:** `int` seconds
- **Example:** `BCP 0 GHWS`

### `GWT` — GET_BEAN_WT
Returns the programmed bean weight.
- **Returns:** `int` grams
- **Example:** `BCP 0 GWT`

### `SWT` — SET_BEAN_WT
Sets the bean weight.
- **param[0]:** grams (int)
- **Example:** `BCP 0 SWT 500`

### `GHSZ` — GET_HISTORY_SIZE
Returns the maximum number of roast profile records the roaster can store.
- **Returns:** `int` max records
- **Example:** `BCP 0 GHSZ`

### `GRP` / `GRPX` — GET_ROAST_PROFILE / GET_ROAST_PROFILE_10X
Returns one roast curve setpoint entry. `GRPX` returns temperature × 10 for higher precision.
- **param[0]:** record index (int)
- **Returns:** `int` time (s), `int` temperature in °C (or × 10 for `GRPX`)
- **Examples:**
  ```
  BCP 0 GRP 0     # get first profile record
  BCP 0 GRPX 0    # same, temperature × 10
  ```

### `GRI` — GET_ROAST_INFO
Returns RMS and mean statistics for a run, scaled × 100.
- **param[0]:** 0 = drop stats, non-0 = roast stats
- **Returns:** `int` RMS × 100, `int` mean × 100
- **Example:** `BCP 0 GRI 0`

### `LRO` — LOG_ROASTER_OPTIONS
Prints the current roaster options bitmask to the log.
- **Example:** `BCP 0 LRO`

### `SRP` / `SRPX` — SET_ROAST_PROFILE / SET_ROAST_PROFILE_10X
Writes one roast curve setpoint entry. `SRPX` interprets temperature as °C × 10.
- **param[0]:** record index (int)
- **param[1]:** time in seconds (int)
- **param[2]:** temperature in °C (int, or × 10 for `SRPX`)
- **Examples:**
  ```
  BCP 0 SRP 0 60 190     # index 0: 60s at 190°C
  BCP 0 SRPX 0 60 1900   # same, using ×10 format
  ```

### `VAL` — GET_VALUE
Returns whether the machine is in the roast-ready state.
- **Returns:** `int` 1 = roast ready, 0 = not ready
- **Example:** `BCP 0 VAL`

### `GRT` — GET_ROAST_TICK
Returns the elapsed roast tick counter.
- **Returns:** `int` tick count
- **Example:** `BCP 0 GRT`

### `GCTR` — GET_COOL_TIME_REMAINING
Returns the remaining cooling timer.
- **Returns:** `int` seconds remaining
- **Example:** `BCP 0 GCTR`

### `BLS` — BEAN_LOAD_STATUS
Returns the bean load gate status.
- **Returns:** `int` BeanGate status
- **Example:** `BCP 0 BLS`

### `GRTC` — GET_ROAST_TEMP_CTL
Returns whether roast termination is temperature-controlled.
- **Returns:** `int` 1 = temperature-controlled, 0 = not
- **Example:** `BCP 0 GRTC`

### `SRTC` — SET_ROAST_TEMP_CTL
Enables or disables temperature-based roast termination.
- **param[0]:** 1 = enable, 0 = disable
- **Example:** `BCP 0 SRTC 1`

### `SPHC` — SET_ROAST_PREHEAT_COEFFICIENTS
Sets the roast limiter preheat curve coefficients.
- **param[0]:** coefficient 1 (int)
- **param[1]:** coefficient 2 (int)
- **Example:** `BCP 0 SPHC 100 50`

### `SMBM` — SET_ROAST_MAIN_BLOWER_MAX
Sets the maximum main blower VFD frequency for roast and manual modes.
- **param[0]:** max frequency (int; stored internally × 10)
- **Example:** `BCP 0 SMBM 60`

### `GMBM` — GET_ROAST_MAIN_BLOWER_MAX
Returns the maximum main blower VFD frequency.
- **Returns:** `int` frequency
- **Example:** `BCP 0 GMBM`

### `GRST` — GET_ROAST_SERVO_TEMP
Returns the roast limiter's current sensor temperature.
- **Returns:** `int` 0 (success flag), `int` temperature in °C × 2
- **Example:** `BCP 0 GRST`

### `GRTS` — GET_ROAST_TEMP_SENSOR
Returns which thermocouple is the roast reference sensor.
- **Returns:** `int` TempSensor::Name enum value (7 = TEMP_DRUM_REAR, 1 = TEMP_FRONT_BEAN_PROBE)
- **Example:** `BCP 0 GRTS`

### `SRTS` — SET_ROAST_TEMP_SENSOR
Selects the roast reference thermocouple.
- **param[0]:** sensor (int; 7 = `TEMP_DRUM_REAR`, 1 = `TEMP_FRONT_BEAN_PROBE`)
- **Examples:**
  ```
  BCP 0 SRTS 7    # use rear drum TC
  BCP 0 SRTS 1    # use front bean probe TC
  ```

### `SB2B` — SET_ENABLE_B2B
Enables or disables back-to-back roasts.
- **param[0]:** 1 = enable, 0 = disable
- **Example:** `BCP 0 SB2B 1`

### `GB2B` — GET_ENABLE_B2B
Returns whether back-to-back roasts are enabled.
- **Returns:** `int` 1 = enabled, 0 = disabled
- **Example:** `BCP 0 GB2B`

### `GRO` — GET_ROAST_OPTIONS
Returns the current roaster options bitmask.
- **Returns:** `int` options bitmask
- **Example:** `BCP 0 GRO`

### `SRO` — SET_ROAST_OPTIONS
Replaces the entire roaster options bitmask.
- **param[0]:** new options bitmask (int)
- **Example:** `BCP 0 SRO 3`

### `SIRO` — SET_INDIVIDUAL_ROAST_OPTIONS
Sets or clears a single roaster option bit.
- **param[0]:** bit mask for the target option (int)
- **param[1]:** 1 = set the bit, 0 = clear the bit
- **Example:** `BCP 0 SIRO 2 1` *(set option bit 1)*

### `SRID` — SET_ROAST_ID
Stores a roast ID string for logging.
- **param[0]:** roast ID string
- **Example:** `BCP 0 SRID "roast-2024-001"`

### `GRID` — GET_ROAST_ID
Returns the stored roast ID string.
- **Returns:** string roast ID
- **Example:** `BCP 0 GRID`

### `SMD` — SET_MANUFACTURING_DATE
Writes the manufacturing date to non-volatile config.
- **param[0]:** date string in `YYYY-MM-DD` format
- **Example:** `BCP 0 SMD "2024-03-15"`

### `GMD` — GET_MANUFACTURING_DATE
Returns the stored manufacturing date.
- **Returns:** string `YYYY-MM-DD`
- **Example:** `BCP 0 GMD`

### `GRPV` — GET_ROAST_PROFILE_VALID
Returns whether the loaded roast curve is valid.
- **Returns:** `int` 1 = valid, 0 = invalid
- **Example:** `BCP 0 GRPV`

### `GRPS` — GET_ROAST_PREHEAT_STATUS
Returns the current preheat phase as a string.
- **Returns:** one of `NONE`, `COOLING`, `HEATING`, `READY`, `PROFILE`, `HOPPER`, `BEANSINHOPPER`, `DROP`, `EXIT`, `TRAY_ERR`
- **Example:** `BCP 0 GRPS`

### `GRPT` — GET_ROAST_PREHEAT_TIME
Returns estimated time remaining to reach preheat ready (0 if not heating/cooling).
- **Returns:** `int` estimated seconds
- **Example:** `BCP 0 GRPT`

### `GPTS` — GET_PREHEAT_TIMEOUT_S
Returns the preheat timeout countdown.
- **Returns:** `int` seconds remaining
- **Example:** `BCP 0 GPTS`

### `GPRS` — GET_PREHEAT_READY_STATUS
Returns whether the machine is in Ready state with no critical failures blocking preheat.
- **Returns:** `int` 1 = ready to preheat, 0 = not ready
- **Example:** `BCP 0 GPRS`

### `GTS` — GET_TRAY_STATUS
Returns the cooling tray presence/state.
- **Returns:** `int` CoolingTray status enum
- **Example:** `BCP 0 GTS`

### `ET` — EMPTY_TRAY
Commands the cooling tray mechanism to empty.
- **Example:** `BCP 0 ET`

### `GCS` — GET_CHAFF_STATUS
Not implemented.
- **Returns:** string `"Not Implemented"`
- **Example:** `BCP 0 GCS`

### `GRIA` — GET_ROAST_INLET_ADJUST
Returns all inlet airflow adjustment register values.
- **Returns:** one `int` per `InletAdjust` item
- **Example:** `BCP 0 GRIA`

### `SRIA` — SET_ROAST_INLET_ADJUST
Writes all inlet airflow adjustment registers and commits to NV flash.
- **param[N]:** value for each `InletAdjust` item in order
- **Example:** `BCP 0 SRIA 1 100 200 50`

### `RIAM` — ROAST_INLET_ADJUST_MODE_SET
Writes only the inlet adjust mode register without disturbing other parameters.
- **param[0]:** mode value (int)
- **Example:** `BCP 0 RIAM 1`

### `GIV` — GET_INPUT_VOLTAGE
Returns the measured AC input voltage.
- **Returns:** `int` vIn (volts)
- **Example:** `BCP 0 GIV`

### `SIV` — SET_INPUT_VOLTAGE
Overrides the measured AC input voltage.
- **param[0]:** voltage (int)
- **Example:** `BCP 0 SIV 240`

### `RAV` — RESET_ACVOLTAGE
Resets the AC voltage measurement state machine.
- **Example:** `BCP 0 RAV`

### `GBR` — GET_BOARD_REVISION
Returns the hardware board revision.
- **Returns:** string revision integer, string revision name
- **Example:** `BCP 0 GBR`

### `TPL` — TOGGLE_PREHEAT_LOGGING
Toggles verbose preheat state machine logging.
- **Returns:** `int` 1 = now enabled, 0 = now disabled
- **Example:** `BCP 0 TPL`

---

## Module: HEATER (`HTR`)

Heater and PID controller tuning. `unit` selects the PID loop:

| Unit value | PID loop |
|---:|---|
| 1 | `ROAST_LIMITER` |
| 2 | `AIR_CONTROLLER` |
| 3 | `BLOWER_LIMITER` |

### `GPID` — GET_PID_PARAMETERS
Returns all three PID gains for the selected controller.
- **Returns:** `int` Kp, `int` Kd, `int` Ki
- **Example:** `HTR 2 GPID` *(air controller gains)*

### `SPID` — SET_PID_PARAMETERS
Sets all three PID gains for the selected controller.
- **param[0]:** Kp (int)
- **param[1]:** Kd (int)
- **param[2]:** Ki (int)
- **Example:** `HTR 2 SPID 100 5 10`

### `SKP` — SET_PID_KP
Sets only the proportional gain for the selected controller.
- **param[0]:** Kp (int)
- **Example:** `HTR 2 SKP 120`

### `SKD` — SET_PID_KD
Sets only the derivative gain for the selected controller.
- **param[0]:** Kd (int)
- **Example:** `HTR 2 SKD 8`

### `SKI` — SET_PID_KI
Sets only the integral gain for the selected controller.
- **param[0]:** Ki (int)
- **Example:** `HTR 2 SKI 15`

### `SPCO` — SET_PID_COEFFICIENTS
Sets all three PID gains for the selected controller and updates the stored defaults. Unlike `SPID`, these values become the new defaults that `loadDefaultParams()` will restore to.
- **param[0]:** Kp (int, 0–1000000)
- **param[1]:** Ki (int, 0–1000000)
- **param[2]:** Kd (int, 0–1000000)
- **Example:** `HTR 2 SPCO 100 15 5`

### `SXPM` — SET_EXP_PERR_MULT
Sets the proportional error multiplier on the roast limiter (experimental tuning).
- **param[0]:** multiplier (int)
- **Example:** `HTR 1 SXPM 2`

### `SXFF` — SET_EXP_FEED_FORWARD
Sets the feed-forward gain on the roast limiter (experimental tuning).
- **param[0]:** kFeedForward (int)
- **Example:** `HTR 1 SXFF 50`

### `SCT` — SET_CONTACTOR
Enables or disables heater relay power.
- **param[0]:** 1 = enable, 0 = disable
- **Examples:**
  ```
  HTR 0 SCT 1    # enable contactor
  HTR 0 SCT 0    # disable contactor
  ```

### `GCT` — GET_CONTACTOR
Returns heater relay state.
- **Returns:** `int` 1 = on, 0 = off
- **Example:** `HTR 0 GCT`

### `STMP` — SET_HEAT_TEMP
Sets the temperature setpoint for the selected PID controller.
- **param[0]:** temperature in °C (int)
- **Example:** `HTR 2 STMP 220` *(set air controller target to 220°C)*

### `SHMT` — SET_HEAT_MAX_TEMP
Sets the maximum temperature limit for the selected PID controller.
- **param[0]:** temperature in °C (int)
- **Example:** `HTR 2 SHMT 260`

### `GTMP` — GET_HEAT_TEMP
Returns the current setpoint of the selected PID controller.
- **Returns:** `int` temperature in °C (rounded)
- **Example:** `HTR 2 GTMP`

### `GHMT` — GET_HEAT_MAX_TEMP
Returns the maximum temperature limit of the selected PID controller.
- **Returns:** `int` temperature in °C (rounded)
- **Example:** `HTR 2 GHMT`

### `GHDC` — GET_HEAT_DUTY_CYCLE
Returns the current duty cycle of the air heater PWM (unit = `2`, AIR_CONTROLLER only).
- **Returns:** `int` duty cycle (0–1000 scale)
- **Example:** `HTR 2 GHDC`

### `SHDC` — SET_HEAT_DUTY_CYCLE
Manually overrides the air heater PWM duty cycle. Requires `allowManualHeaterControl`.
- **param[0]:** duty cycle (int, 0–1000)
- **Example:** `HTR 2 SHDC 500` *(50% duty cycle)*

### `SHPC` — SET_HEAT_PID_CONTROL
Enables or disables PID closed-loop control of the air heater. Requires `allowManualHeaterControl`.
- **param[0]:** 1 = PID in control, 0 = external/manual
- **Example:** `HTR 2 SHPC 1`

### `GHTT` — GET_HEAT_TARGET_TEMP
Returns the setpoint of the selected PID controller.
- **Returns:** `int` temperature in °C (rounded)
- **Example:** `HTR 2 GHTT`

### `SHMP` — SET_HEAT_MAX_POWER
Sets the maximum duty cycle percentage for the selected PID controller.
- **param[0]:** max power percent (int)
- **Example:** `HTR 2 SHMP 80` *(max 80%)*

### `GHMP` — GET_HEAT_MAX_POWER
Returns the maximum duty cycle percentage for the selected PID controller.
- **Returns:** `int` percent
- **Example:** `HTR 2 GHMP`

### `GMDC` — GET_LIMITER_MAX_DUTY_CYCLE
Returns the raw `_maxDutyCycle` value for a Limiter controller. On Limiter units this equals the max temperature set via `setMaxTemp`. Only valid for Limiter units.

| Unit value | PID loop |
|---:|---|
| 1 | `ROAST_LIMITER` |
| 3 | `BLOWER_LIMITER` |

- **Returns:** `int` raw max duty cycle (equals max temperature in °C for Limiter units)
- **Examples:**
  ```
  HTR 1 GMDC    # roast limiter max duty cycle
  HTR 3 GMDC    # blower limiter max duty cycle
  ```

### `SHAP` — SET_HEAT_AC_POWER
Enables or disables the heater relay.
- **param[0]:** 1 = on, 0 = off
- **Example:** `HTR 0 SHAP 1`

### `GHAP` — GET_HEAT_AC_POWER
Returns whether the heater relay is energized.
- **Returns:** `int` 1 = on, 0 = off
- **Example:** `HTR 0 GHAP`

### `TGHL` — TOGGLE_HEATER_LOGS
Toggles verbose heater logging on/off.
- **Returns:** `int` 1 = now enabled, 0 = now disabled
- **Example:** `HTR 0 TGHL`

### `SHON` — SET_HEATER_ON
*(Only available when `DEBUG_HEATER` is defined)* Forces the heater to the On state directly.
- **Example:** `HTR 0 SHON`

### `SHOF` — SET_HEATER_OFF
*(Only available when `DEBUG_HEATER` is defined)* Forces the heater to the Off state directly.
- **Example:** `HTR 0 SHOF`

---

## Module: BLU (`BLU`)

Bellwether Loader Unit (bulk autoloader) control. Unit is always `0`.

### `BRSTX` — BLU_RESET
Resets the BLU loader subsystem.
- **Returns:** `int` 0
- **Example:** `BLU 0 BRSTX`

### `GALWX` — BLU_GET_WEIGHT
Returns the most recently cached weight reading from the BLU scale.
- **Returns:** string weight (e.g. `"1.5"` kg)
- **Example:** `BLU 0 GALWX`

### `SALLX` — BLU_LOAD_BEANS_INTO_HOPPER
Commands the BLU to transfer beans into the hopper. Blocked if hopper has beans, status is unknown, or `RoasterHotTest` mode is active.
- **Returns:** `int` 0 on success
- **Example:** `BLU 0 SALLX`

### `GALVX` — BLU_GET_VERSION
Returns the cached BLU firmware version string.
- **Returns:** string version
- **Example:** `BLU 0 GALVX`

### `GALTX` — BLU_TARE_SCALE
Tares (zeroes) the BLU scale.
- **Returns:** `int` 0
- **Example:** `BLU 0 GALTX`

### `CALI` — BLU_CALIBRATE_SCALE
Runs the 3 kg calibration routine on the BLU scale.
- **Returns:** `int` 0
- **Example:** `BLU 0 CALI`

### `SALPX` — BLU_PURGE_CHUTE
Commands the BLU to purge the loading chute.
- **Returns:** `int` 0
- **Example:** `BLU 0 SALPX`

### `SALCX` — BLU_CHANGE_BEANS
Initiates a bean variety change sequence.
- **Returns:** `int` 0
- **Example:** `BLU 0 SALCX`

### `SASSX` — BLU_STOP
Stops any active BLU operation.
- **Returns:** `int` 0
- **Example:** `BLU 0 SASSX`

### `SALXX` — BLU_EXIT_BEANS_FROM_TRAY
Commands the BLU to transfer roasted beans out of the cooling tray.
- **Returns:** `int` 0
- **Example:** `BLU 0 SALXX`

### `SALSH` — BLU_SHAKE_TRAY
Shakes the cooling tray: half a motor-shaft turn open and half a turn closed, four times, to level the beans.
- **Returns:** `int` 0
- **Example:** `BLU 0 SALSH`

### `WTM` — BLU_WAKE_TRAY_MOTOR
Sends the BLU cooling tray stepper to its home position.
- **Returns:** `int` 0
- **Example:** `BLU 0 WTM`

### `BTO` — BLU_TRAY_OPEN
Manually opens the BLU cooling tray through its full exit travel. The motor stays energized so the tray holds open.
- **Returns:** `int` 0
- **Example:** `BLU 0 BTO`

### `BTC` — BLU_TRAY_CLOSE
Manually closes the BLU cooling tray back to the position it opened from.
- **Returns:** `int` 0
- **Example:** `BLU 0 BTC`

### `BGTS` — BLU_GET_TRAY_STATUS
Returns the current status of the BLU cooling tray.
- **Returns:** `int` 0, `int` tray status enum
- **Example:** `BLU 0 BGTS`

### `GALSX` — BLU_GET_AUTOLOADER_PRSNT
Returns whether a bulk autoloader is attached.
- **Returns:** `int` 1 = present, 0 = absent
- **Example:** `BLU 0 GALSX`

### `GALXX` — BLU_GET_COLLECTOR_PRSNT
Returns whether an auto-chaff collector is attached.
- **Returns:** `int` 1 = present, 0 = absent
- **Example:** `BLU 0 GALXX`

### `GTHO` — GET_TRAY_HOME_OFFSET
Returns the BLU cooling tray home position offset from NV flash.
- **Returns:** `int` offset in steps
- **Example:** `BLU 0 GTHO`

### `STHO` — SET_TRAY_HOME_OFFSET
Saves a new BLU cooling tray home position offset to NV flash and closes the tray to apply it.
- **param[0]:** offset in steps (int)
- **Example:** `BLU 0 STHO 10`
