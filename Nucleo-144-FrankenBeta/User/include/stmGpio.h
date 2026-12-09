// ---------------------------------------------------------------------------
// stmGpio.h
//
// Description: STM32 GPIO Ports and Pins, header
//
// Created: 2023-11-30
// ---------------------------------------------------------------------------

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "stm32f4xx_hal.h"
#include "config.h"

// Enumerate all GPIO ports on the STM32F429
enum class GPIO
{
  Invalid = -1,
  //
  // Raw port / pin definitions, for debug use only
  // Release code shall only use the signal names later
  // in this enum
  //
  PA0,
  PA1,
  PA2,
  PA3,
  PA4,
  PA5,
  PA6,
  PA7,
  PA8,
  PA9,
  PA10,
  PA11,
  PA12,
  PA13,
  PA14,
  PA15,
  PB0,
  PB1,
  PB2,
  PB3,
  PB4,
  PB5,
  PB6,
  PB7,
  PB8,
  PB9,
  PB10,
  PB11,
  PB12,
  PB13,
  PB14,
  PB15,
  PC0,
  PC1,
  PC2,
  PC3,
  PC4,
  PC5,
  PC6,
  PC7,
  PC8,
  PC9,
  PC10,
  PC11,
  PC12,
  PC13,
  PC14,
  PC15,
  PD0,
  PD1,
  PD2,
  PD3,
  PD4,
  PD5,
  PD6,
  PD7,
  PD8,
  PD9,
  PD10,
  PD11,
  PD12,
  PD13,
  PD14,
  PD15,
  PE0,
  PE1,
  PE2,
  PE3,
  PE4,
  PE5,
  PE6,
  PE7,
  PE8,
  PE9,
  PE10,
  PE11,
  PE12,
  PE13,
  PE14,
  PE15,
  PF0,
  PF1,
  PF2,
  PF3,
  PF4,
  PF5,
  PF6,
  PF7,
  PF8,
  PF9,
  PF10,
  PF11,
  PF12,
  PF13,
  PF14,
  PF15,
  PG0,
  PG1,
  PG2,
  PG3,
  PG4,
  PG5,
  PG6,
  PG7,
  PG8,
  PG9,
  PG10,
  PG11,
  PG12,
  PG13,
  PG14,
  PG15,
  NumGPIO,

  // Signal definitions, for use in code. These are defined in terms of the raw pins above
  //
  // Config::sr1MainBdA1() signals
  //
  FirstSignal = NumGPIO,
  AG_SPI3_NCS4n = FirstSignal,
  AG_DIR_GPIO,
  AG_ENABLE_GPIO,
  AG_FAULT_GPIO,
  AG_SLEEP_GPIO,
  AG_STEP_TIM13_CH1,
  AG_STALL_GPIO_PG12,
  AG_TACH_TIM11_CH1,
  BL_SPI3_NCS1n,
  BL_DIR_GPIO,
  BL_ENABLE_GPIO,
  BL_FAULTn_GPIO,
  BL_SLEEPn_GPIO,
  BL_STEP_TIM10_CH1,
  BLDC_I2C2_SCL,
  BLDC_I2C2_SDA,
  BLU_SPI3_NCS5n,
  BLU_UART7_RX_ENBn,
  BLU_UART7_Rx,
  BLU_UART7_TX_ENB,
  BLU_UART7_Tx,
  BLU_BUCKET_LATCH_PRSNT_GPIO,
  BLU_COOL_ASSY_PRSNTn_GPIO,
  BLU_COOLING_TRAY_CLOSED_GPIO,
  BLU_DIR_GPIO,
  BLU_ENABLE_GPIO,
  BLU_FAULTn_GPIO,
  BLU_SLEEPn_GPIO,
  BLU_STEP_TIM14_CH1,
  BOARD_ID0_GPIO,
  BOARD_ID1_GPIO,
  BOARD_ID2_GPIO,
  BOARD_ID3_GPIO,
  BS_SPI3_NCS2n,
  BS_DIR_GPIO,
  BS_ENABLE_GPIO,
  BS_FAULTn_GPIO,
  BS_SLEEPn_GPIO,
  BS_STEP_TIM11_CH1,
  BYP_SPI3_NCS3n,
  BYP_DIR_GPIO,
  BYP_ENABLE_GPIO,
  BYP_FAULTn_GPIO,
  BYP_SLEEPn_GPIO,
  BYP_STEP_TIM12_CH1,
  CF_12V_ENA_GPIO,
  CF_48V1_ENA_GPIO,
  CF_48V2_ENA_GPIO,
  COOLING_SEALED_GPIO,
  EB1_DIR_GPIO,
  EB1_DRVOFF_GPIO,
  EB1_FAULTn_GPIO,
  EB1_PWM_TIM3_CH1,
  EB1TACH_TIM4_CH1,
  EB2_DIR_GPIO,
  EB2_DRVOFF_GPIO,
  EB2_FAULTn_GPIO,
  EB2_PWM_TIM8_CH3,
  EB2_PWM_TIM3_CH3,
  EXTBL_PWM_TIM3_CH2,
  EB2TACH_TIM4_CH2,
  FW_USART2_RX,
  FW_USART2_TX,
  HTR_I_ADC12_IN8,
  HTR_I_FAULTn_GPIO,
  HTR_PWM_GPIO,
  HTR_THERM_IN_GPIO,
  MB_DIR_GPIO,
  MB_DRVOFF_GPIO,
  MB_FAULTn_GPIO,
  MB_PWM_TIM3_CH4,
  MB_TACH_TIM9_CH1,
  PP_PWM_TIM8_CH1,
  PP_TACH_TIM10_CH1,
  RLY_COIL_IN_GPIO,
  RLY_HOLD_FFD_GPIO,
  RLY_MOM_FFCK_GPIO,
  SBC_USART3_RX,
  SBC_USART3_TX,
  STPR_SPI3_MISO,
  STPR_SPI3_MOSI,
  STPR_SPI3_SCK,
  TC1_I2C1_SCL,
  TC1_I2C1_SDA,
  TC2_I2C3_SCL,
  TC2_I2C3_SDA,
  U1_TACH_TIM4_CH1,
  SPARE1_GPIO,
  SPARE6_GPIO,
  SPARE9_GPIO,
  SPARE7_GPIO,
  CF_I2VMUX_ADC123_IN12,
  CF_24V_ENA_GPIO,
  Unused_GPIO_PD12,
  CHAFF_GPIO,
  AG_SPI4_NCS1n,
  D8711_SPI4_MOSI,
  D8711_SPI4_SCK,
  D8711_SPI4_MISO,
  ALT_SAFETY_IL_GPIO,
  IL_FUTURE_GPIO,
  I2VMUX_A0_GPIO,
  I2VMUX_A1_GPIO,
  CF_48V3_ENA_GPIO,
  BYP_STEP_GPIO,
  LastSignalPlus1,
};


class StmGpio
{
  public:

    // StmGpio(); Never instantiate
    virtual ~StmGpio(){};

    //---------------------------------------------------------------------
    //
    // Getters
    //

    static GPIO_TypeDef*  port(GPIO const gpio)
    {
      GPIO hal_gpio = halGpio(gpio);
      return ports[static_cast<std::size_t>(hal_gpio)].port;
    };
    static uint16_t       pin(GPIO const gpio)
    {
      GPIO hal_gpio = halGpio(gpio);
      return ports[static_cast<std::size_t>(hal_gpio)].pin;
    };

  private:

    static constexpr std::size_t NumPorts = static_cast<std::size_t>(GPIO::NumGPIO);
    static constexpr std::size_t NumSignals = static_cast<std::size_t>(GPIO::LastSignalPlus1) -
                                              static_cast<std::size_t>(GPIO::FirstSignal);

    struct HAL_GPIO {
      GPIO_TypeDef* port;
      uint16_t      pin;
    };

    static std::array<HAL_GPIO, NumPorts> const ports;

    struct SIGNAL {
      GPIO revA;
      GPIO revC;
      GPIO revD;
    };

    static std::array<SIGNAL, NumSignals> const signals;

    static GPIO halGpio(GPIO const gpio);

};
