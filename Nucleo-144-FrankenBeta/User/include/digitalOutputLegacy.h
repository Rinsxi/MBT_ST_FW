// ---------------------------------------------------------------------------
// digitalOutputLegacy.h
//
// Description: Controls a digital output.
//
// Created: 8/24/2015
// ---------------------------------------------------------------------------

public:

  enum Name {
    Invalid           = -1,
    DIGITAL_OUTPUT_0  = 0,
    I2C2_SDA          = DIGITAL_OUTPUT_0,
    DIGITAL_OUTPUT_1,
    DIGITAL_OUTPUT_2,
    DIGITAL_OUTPUT_3,
    DIGITAL_OUTPUT_4,
    DIGITAL_OUTPUT_5,
    DIGITAL_OUTPUT_6,
    DIGITAL_OUTPUT_7,
    DIGITAL_OUTPUT_8,
    DIGITAL_OUTPUT_9,
    DIGITAL_OUTPUT_10,
    DIGITAL_OUTPUT_11,
    DIGITAL_OUTPUT_12,
    DIGITAL_OUTPUT_13,
    DIGITAL_OUTPUT_14,
    DIGITAL_OUTPUT_16,
    DIGITAL_OUTPUT_17,
    DIGITAL_OUTPUT_18,
    DIGITAL_OUTPUT_19,
    DIGITAL_OUTPUT_20,
    DIGITAL_OUTPUT_21,
    DIGITAL_OUTPUT_22,
    DIGITAL_OUTPUT_23,
    DIGITAL_OUTPUT_24,
    DIGITAL_OUTPUT_25,
    DIGITAL_OUTPUT_26,
    DIGITAL_OUTPUT_27,
    DIGITAL_OUTPUT_28,
    DIGITAL_OUTPUT_29,
    DIGITAL_OUTPUT_30,
    DIGITAL_OUTPUT_31,
    DIGITAL_OUTPUT_32,
    DIGITAL_OUTPUT_33,
    DIGITAL_OUTPUT_34,
    DIGITAL_OUTPUT_35,
    RS485_DE6,
    RS485_DE8,
    RS485_DE7,
    RS485_RD7,
    RS485_RD8,
    CAT_HEATER,
    AUX_HEATER,
    DRUM_HEATER,
    DEBUG_LED,
    COOL_LED,
    ROAST_LED,
    READY_LED,
    POWER_LED,
    ERROR_LED,
    BD_ENABLE_1P3,
    DISABLE_ROASTER_ACTIVE,
    USB_HUB_RESET,
    EEPROM_WRITE_CONTROL,
    TEST_SYNC,
    DEBUG_SYNC,
    DOUT_SPARE = 99,
    // Legacy SPI pins (obsolete, kept for compatibility)
    SPI_CS1 = 100,
    SPI_CS2,
    SPI_CS3,
    SPI_CS4,
    SPI_CS5,
    SPI_AD0,
    SPI_AD1,
    SPI_AD2,
    SPI_MUX,
    LAST_PIN,
  };

  void          portPinLegacy( Name const);

