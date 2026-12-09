// ---------------------------------------------------------------------------
// digitalOutputLegacy.cpp
//    
// Created: 9/2/2015
// ---------------------------------------------------------------------------

#include <stdio.h>   // for NULL
#include "digitalOutput.h"
#include "hardwareDefines.h"

void
DigitalOutput::portPinLegacy( Name const name)
{

  switch (name) {
    case DIGITAL_OUTPUT_0:
      _gpioPort = DIGITAL_OUTPUT_0_PORT();
      _gpioPin  = DIGITAL_OUTPUT_0_PIN();
      break;
    case DIGITAL_OUTPUT_1:
      _gpioPort = DIGITAL_OUTPUT_1_PORT();
      _gpioPin  = DIGITAL_OUTPUT_1_PIN();
      break;
#if 0
    case DIGITAL_OUTPUT_2:
      _gpioPort = DIGITAL_OUTPUT_2_PORT();
      _gpioPin  = DIGITAL_OUTPUT_2_PIN();
      break;
#endif
    case DIGITAL_OUTPUT_3:
      _gpioPort = DIGITAL_OUTPUT_3_PORT();
      _gpioPin  = DIGITAL_OUTPUT_3_PIN();
      break;
    case DIGITAL_OUTPUT_4:
      _gpioPort = DIGITAL_OUTPUT_4_PORT();
      _gpioPin  = DIGITAL_OUTPUT_4_PIN();
      break;
    case DIGITAL_OUTPUT_5:
      _gpioPort = DIGITAL_OUTPUT_5_PORT();
      _gpioPin  = DIGITAL_OUTPUT_5_PIN();
      break;
    case DIGITAL_OUTPUT_6:
        _gpioPort = DIGITAL_OUTPUT_6_PORT();
        _gpioPin  = DIGITAL_OUTPUT_6_PIN();
      break;
    case DIGITAL_OUTPUT_7:
        _gpioPort = DIGITAL_OUTPUT_7_PORT();
        _gpioPin  = DIGITAL_OUTPUT_7_PIN();
      break;
    case DIGITAL_OUTPUT_8:
      _gpioPort = DIGITAL_OUTPUT_8_PORT();
      _gpioPin  = DIGITAL_OUTPUT_8_PIN();
      break;
    case DIGITAL_OUTPUT_9:
      _gpioPort = DIGITAL_OUTPUT_9_PORT();
      _gpioPin  = DIGITAL_OUTPUT_9_PIN();
      break;
    case DIGITAL_OUTPUT_10:
      _gpioPort = DIGITAL_OUTPUT_10_PORT();
      _gpioPin  = DIGITAL_OUTPUT_10_PIN();
      break;
    case DIGITAL_OUTPUT_11:
      _gpioPort = DIGITAL_OUTPUT_11_PORT();
      _gpioPin  = DIGITAL_OUTPUT_11_PIN();
      break;
    case DIGITAL_OUTPUT_12:
      _gpioPort = DIGITAL_OUTPUT_12_PORT();
      _gpioPin  = DIGITAL_OUTPUT_12_PIN();
      break;
    case DIGITAL_OUTPUT_13:
        _gpioPort = DIGITAL_OUTPUT_13_PORT();
        _gpioPin  = DIGITAL_OUTPUT_13_PIN();
      break;
    case DIGITAL_OUTPUT_14:
      _gpioPort = DIGITAL_OUTPUT_14_PORT();
      _gpioPin  = DIGITAL_OUTPUT_14_PIN();
      break;
    case DIGITAL_OUTPUT_16:
      _gpioPort = DIGITAL_OUTPUT_16_PORT();
      _gpioPin  = DIGITAL_OUTPUT_16_PIN();
      break;
    case DIGITAL_OUTPUT_17:
      _gpioPort = DIGITAL_OUTPUT_17_PORT();
      _gpioPin  = DIGITAL_OUTPUT_17_PIN();
      break;
    case DIGITAL_OUTPUT_18:
      _gpioPort = DIGITAL_OUTPUT_18_PORT();
      _gpioPin  = DIGITAL_OUTPUT_18_PIN();
      break;
    case DIGITAL_OUTPUT_19:
      _gpioPort = DIGITAL_OUTPUT_19_PORT();
      _gpioPin  = DIGITAL_OUTPUT_19_PIN();
      break;
    case DIGITAL_OUTPUT_20:
      _gpioPort = DIGITAL_OUTPUT_20_PORT();
      _gpioPin  = DIGITAL_OUTPUT_20_PIN();
      break;
    case DIGITAL_OUTPUT_21:
      _gpioPort = DIGITAL_OUTPUT_21_PORT();
      _gpioPin  = DIGITAL_OUTPUT_21_PIN();
      break;
    case DIGITAL_OUTPUT_22:
      _gpioPort = DIGITAL_OUTPUT_22_PORT();
      _gpioPin  = DIGITAL_OUTPUT_22_PIN();
      break;
    case DIGITAL_OUTPUT_23:
      _gpioPort = DIGITAL_OUTPUT_23_PORT();
      _gpioPin  = DIGITAL_OUTPUT_23_PIN();
      break;
    case DIGITAL_OUTPUT_24:
      _gpioPort = DIGITAL_OUTPUT_24_PORT();
      _gpioPin  = DIGITAL_OUTPUT_24_PIN();
      break;
    case DIGITAL_OUTPUT_25:
      _gpioPort = DIGITAL_OUTPUT_25_PORT();
      _gpioPin  = DIGITAL_OUTPUT_25_PIN();
      break;
    case DIGITAL_OUTPUT_26:
      _gpioPort = DIGITAL_OUTPUT_26_PORT();
      _gpioPin  = DIGITAL_OUTPUT_26_PIN();
      break;
    case DIGITAL_OUTPUT_27:
      _gpioPort = DIGITAL_OUTPUT_27_PORT();
      _gpioPin  = DIGITAL_OUTPUT_27_PIN();
      break;
    case DIGITAL_OUTPUT_28:
      _gpioPort = DIGITAL_OUTPUT_28_PORT();
      _gpioPin  = DIGITAL_OUTPUT_28_PIN();
      break;
    case DIGITAL_OUTPUT_29:
      _gpioPort = DIGITAL_OUTPUT_29_PORT();
      _gpioPin  = DIGITAL_OUTPUT_29_PIN();
      break;
    case DIGITAL_OUTPUT_30:
      _gpioPort = DIGITAL_OUTPUT_30_PORT();
      _gpioPin  = DIGITAL_OUTPUT_30_PIN();
      break;
    case DIGITAL_OUTPUT_31:
      _gpioPort = DIGITAL_OUTPUT_31_PORT();
      _gpioPin  = DIGITAL_OUTPUT_31_PIN();
      break;
    case DIGITAL_OUTPUT_32:
      _gpioPort = DIGITAL_OUTPUT_32_PORT();
      _gpioPin  = DIGITAL_OUTPUT_32_PIN();
      break;
    case DIGITAL_OUTPUT_33:
      _gpioPort = DIGITAL_OUTPUT_33_PORT();
      _gpioPin  = DIGITAL_OUTPUT_33_PIN();
      break;
    case DIGITAL_OUTPUT_34:
      _gpioPort = DIGITAL_OUTPUT_34_PORT();
      _gpioPin  = DIGITAL_OUTPUT_34_PIN();
      break;
    case DIGITAL_OUTPUT_35:
      _gpioPort = DIGITAL_OUTPUT_35_PORT();
      _gpioPin  = DIGITAL_OUTPUT_35_PIN();
      break;



    case RS485_DE6:
      _gpioPort = COMM_DRV_ENA6_PORT();
      _gpioPin  = COMM_DRV_ENA6_PIN();
      break;
    case RS485_DE8:
      _gpioPort = COMM_DRV_ENA8_PORT();
      _gpioPin  = COMM_DRV_ENA8_PIN();
      break;
    case RS485_DE7:
      _gpioPort = COMM_DRV_ENA7_PORT();
      _gpioPin  = COMM_DRV_ENA7_PIN();
      break;
    case RS485_RD7: // Receiver Disable
      _gpioPort = COMM_DRV_RD7_PORT();
      _gpioPin  = COMM_DRV_RD7_PIN();
      break;
    case RS485_RD8: // Receiver Disable
      _gpioPort = COMM_DRV_RD8_PORT();
      _gpioPin  = COMM_DRV_RD8_PIN();
      break;
    case CAT_HEATER:
        _gpioPort = CAT_HEATER_PORT();
        _gpioPin  = CAT_HEATER_PIN();
      break;
    case AUX_HEATER:
        _gpioPort = AUX_HEATER_PORT();
        _gpioPin  = AUX_HEATER_PIN();
      break;
    case DRUM_HEATER:
        _gpioPort = DRUM_HEATER_PORT();
        _gpioPin  = DRUM_HEATER_PIN();
      break;
    case DEBUG_LED:
      _gpioPort = DEBUG_LED_PORT();
      _gpioPin  = DEBUG_LED_PIN();
      _outputType = OUTPUT_OPEN_DRAIN;
      break;
    case COOL_LED:
      _gpioPort = COOL_LED_PORT();
      _gpioPin  = COOL_LED_PIN();
      _outputType = OUTPUT_OPEN_DRAIN;
      break;
    case ROAST_LED:
      _gpioPort = ROAST_LED_PORT();
      _gpioPin  = ROAST_LED_PIN();
      _outputType = OUTPUT_OPEN_DRAIN;
      break;
    case READY_LED:
      _gpioPort = READY_LED_PORT();
      _gpioPin  = READY_LED_PIN();
      _outputType = OUTPUT_OPEN_DRAIN;
      break;
    case POWER_LED:
      _gpioPort = POWER_LED_PORT();
      _gpioPin  = POWER_LED_PIN();
      _outputType = OUTPUT_OPEN_DRAIN;
      break;
    case ERROR_LED:
      _gpioPort = ERROR_LED_PORT();
      _gpioPin  = ERROR_LED_PIN();
      _outputType = OUTPUT_OPEN_DRAIN;
      break;
    case BD_ENABLE_1P3:
      _gpioPort = BD_ENABLE_1P3_PORT();
      _gpioPin  = BD_ENABLE_1P3_PIN();
      _outputType = OUTPUT_OPEN_DRAIN;
      break;
    case USB_HUB_RESET:
      _gpioPort = USB_HUB_RESET_PORT();
      _gpioPin  = USB_HUB_RESET_PIN();
      break;
    case EEPROM_WRITE_CONTROL:
      _gpioPort = SN_WC_PORT();
      _gpioPin  = SN_WC_PIN();
      break;
    case TEST_SYNC:
      _gpioPort = TEST_SYNC_PORT();
      _gpioPin  = TEST_SYNC_PIN();
      break;
    case DEBUG_SYNC:
      _gpioPort = DEBUG_SYNC_PORT();
      _gpioPin  = DEBUG_SYNC_PIN();
      break;
    case DOUT_SPARE:
    default:
      //  The nullptr value of _gpioPort means nothing ever happens
      _gpioPort = nullptr;
      break;
  }
}

