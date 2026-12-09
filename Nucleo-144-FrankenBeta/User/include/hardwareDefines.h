// ---------------------------------------------------------------------------
// hardwareDefines.h
//
// Description: Contains hardware-related #defines for use in user code. If
//   the Cube configuration changes and the Cube code is regenerated, this
//   file may need to be edited by hand to match the new Cube output.
//
// Created: 8/24/2015
// ---------------------------------------------------------------------------

#pragma once

#include "config.h"
#include "digitalInput.h"

//
//  assorted non-opto digital inputs
//

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_0_PORT()    {return GPIOC;};
static constexpr uint16_t       DIGITAL_INPUT_0_PIN()     {return GPIO_PIN_13;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_1_PORT()    {return Config::ctlBoard() ? GPIOA      : (Config::aioGplus() ? GPIOA : GPIOF); };
static constexpr uint16_t       DIGITAL_INPUT_1_PIN()     {return Config::ctlBoard() ? GPIO_PIN_1 : (Config::aioGplus() ? GPIO_PIN_1 :GPIO_PIN_0); };

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_2_PORT()    {return Config::ctlBoard() ? GPIOA      : (Config::aioGplus() ? GPIOA : GPIOF); };
static constexpr uint16_t       DIGITAL_INPUT_2_PIN()     {return Config::ctlBoard() ? GPIO_PIN_2 : (Config::aioGplus() ? GPIO_PIN_2 : GPIO_PIN_1) ;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_3_PORT()    {return GPIOF;};       //same in all hardware
static constexpr uint16_t       DIGITAL_INPUT_3_PIN()     {return GPIO_PIN_2;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_4_PORT()    {return GPIOG;};       //same in all hardware
static constexpr uint16_t       DIGITAL_INPUT_4_PIN()     {return GPIO_PIN_0;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_5_PORT()    {return GPIOG;};       //same in all hardware
static constexpr uint16_t       DIGITAL_INPUT_5_PIN()     {return GPIO_PIN_1;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_6_PORT()    {return GPIOE;};       //same in all hardware
static constexpr uint16_t       DIGITAL_INPUT_6_PIN()     {return GPIO_PIN_7;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_7_PORT()    {return GPIOE;};       //same in all hardware
static constexpr uint16_t       DIGITAL_INPUT_7_PIN()     {return GPIO_PIN_8;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_8_PORT()    {return GPIOD;};       //same in all hardware
static constexpr uint16_t       DIGITAL_INPUT_8_PIN()     {return GPIO_PIN_0;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_9_PORT()    {return GPIOD;};       //same in all hardware
static constexpr uint16_t       DIGITAL_INPUT_9_PIN()     {return GPIO_PIN_1;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_10_PORT()   {return GPIOD;};       //same in all hardware
static constexpr uint16_t       DIGITAL_INPUT_10_PIN()    {return GPIO_PIN_3;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_11_PORT()   {return GPIOD;};       //same in all hardware
static constexpr uint16_t       DIGITAL_INPUT_11_PIN()    {return GPIO_PIN_4;};

// The next four (12..15) shadow the timer 1 ch1..4 for use as GPIO
static constexpr GPIO_TypeDef*  DIGITAL_INPUT_12_PORT()   {return GPIOE;};
static constexpr uint16_t       DIGITAL_INPUT_12_PIN()    {return GPIO_PIN_10;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_13_PORT()   {return GPIOA;};
static constexpr uint16_t       DIGITAL_INPUT_13_PIN()    {return GPIO_PIN_9;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_14_PORT()   {return GPIOA;};
static constexpr uint16_t       DIGITAL_INPUT_14_PIN()    {return GPIO_PIN_10;};

// OPTO_17 was the roaster active input on A I/O boards
static constexpr GPIO_TypeDef*  DIGITAL_INPUT_17_PORT()   {return Config::ctlBdDplus() ? GPIOD      : GPIOE;};
static constexpr uint16_t       DIGITAL_INPUT_17_PIN()    {return Config::ctlBdDplus() ? GPIO_PIN_7 : GPIO_PIN_3;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_18_PORT()   {return GPIOF;};
static constexpr uint16_t       DIGITAL_INPUT_18_PIN()    {return GPIO_PIN_8;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_19_PORT()   {return GPIOC;};
static constexpr uint16_t       DIGITAL_INPUT_19_PIN()    {return GPIO_PIN_11;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_20_PORT()   {return GPIOA;};
static constexpr uint16_t       DIGITAL_INPUT_20_PIN()    {return GPIO_PIN_5;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_21_PORT()   {return GPIOG;};        // 12V Monitor
static constexpr uint16_t       DIGITAL_INPUT_21_PIN()    {return GPIO_PIN_10;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_22_PORT()   {return GPIOC;};
static constexpr uint16_t       DIGITAL_INPUT_22_PIN()    {return GPIO_PIN_10;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_23_PORT()   {return GPIOC;};
static constexpr uint16_t       DIGITAL_INPUT_23_PIN()    {return GPIO_PIN_12;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_24_PORT()   {return GPIOF;};        // 24V Motor Monitor
static constexpr uint16_t       DIGITAL_INPUT_24_PIN()    {return GPIO_PIN_5;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_25_PORT()   {return GPIOG;};
static constexpr uint16_t       DIGITAL_INPUT_25_PIN()    {return GPIO_PIN_0;};

static constexpr GPIO_TypeDef*  DIGITAL_INPUT_25A_PORT()  {return GPIOG;};
static constexpr uint16_t       DIGITAL_INPUT_25A_PIN()   {return GPIO_PIN_8;};

static constexpr GPIO_TypeDef*  IN_TIM1_CH1_PORT()        {return GPIOE;};
static constexpr uint16_t       IN_TIM1_CH1_PIN()         {return GPIO_PIN_9;};

static constexpr GPIO_TypeDef*  IN_TIM1_CH2_PORT()        {return GPIOA;};
static constexpr uint16_t       IN_TIM1_CH2_PIN()         {return GPIO_PIN_9;};

static constexpr GPIO_TypeDef*  IN_TIM1_CH3_PORT()        {return GPIOA;};
static constexpr uint16_t       IN_TIM1_CH3_PIN()         {return GPIO_PIN_10;};

static constexpr GPIO_TypeDef*  IN_TIM1_CH4_PORT()        {return GPIOE;};
static constexpr uint16_t       IN_TIM1_CH4_PIN()         {return GPIO_PIN_14;};

// IO Expanders
static constexpr DigitalInput::Device DIGITAL_INPUT_100_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_100_PIN()   {return 0;};

static constexpr DigitalInput::Device DIGITAL_INPUT_101_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_101_PIN()   {return 1;};

static constexpr DigitalInput::Device DIGITAL_INPUT_102_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_102_PIN()   {return 2;};

static constexpr DigitalInput::Device DIGITAL_INPUT_103_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_103_PIN()   {return 3;};

static constexpr DigitalInput::Device DIGITAL_INPUT_104_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_104_PIN()   {return 4;};

static constexpr DigitalInput::Device DIGITAL_INPUT_105_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_105_PIN()   {return 5;};

static constexpr DigitalInput::Device DIGITAL_INPUT_106_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_106_PIN()   {return 6;};

static constexpr DigitalInput::Device DIGITAL_INPUT_107_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_107_PIN()   {return 7;};

static constexpr DigitalInput::Device DIGITAL_INPUT_108_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_108_PIN()   {return 8;};

static constexpr DigitalInput::Device DIGITAL_INPUT_109_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_109_PIN()   {return 9;};

static constexpr DigitalInput::Device DIGITAL_INPUT_110_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_110_PIN()   {return 10;};

static constexpr DigitalInput::Device DIGITAL_INPUT_111_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_111_PIN()   {return 11;};

static constexpr DigitalInput::Device DIGITAL_INPUT_112_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_112_PIN()   {return 12;};

static constexpr DigitalInput::Device DIGITAL_INPUT_113_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_113_PIN()   {return 13;};

static constexpr DigitalInput::Device DIGITAL_INPUT_114_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_114_PIN()   {return 14;};

static constexpr DigitalInput::Device DIGITAL_INPUT_115_DEVICE(){return DigitalInput::TI_16BIT_IOX;};
static constexpr uint16_t             DIGITAL_INPUT_115_PIN()   {return 15;};
//
//  optos
//


//
//  digital outputs
//

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_0_PORT()   {return GPIOF;};        //same as din1 through rev E, not used
static constexpr uint16_t       DIGITAL_OUTPUT_0_PIN()    {return GPIO_PIN_0;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_1_PORT()   {return GPIOB;};        //usart. In v2 this is I2C1_SDA see I2C1_SDA_PIN()
static constexpr uint16_t       DIGITAL_OUTPUT_1_PIN()    {return GPIO_PIN_7;};


static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_2_PORT()   {return GPIOB;};        //unused. In v2 this tach for cooler-blower. It gets assigned by timer init.
static constexpr uint16_t       DIGITAL_OUTPUT_2_PIN()    {return GPIO_PIN_14;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_3_PORT()   {return GPIOG;};        //same in all hardware
static constexpr uint16_t       DIGITAL_OUTPUT_3_PIN()    {return GPIO_PIN_5;}; 

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_4_PORT()   {return GPIOD;};        //same in all hardware
static constexpr uint16_t       DIGITAL_OUTPUT_4_PIN()    {return GPIO_PIN_10;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_5_PORT()   {return GPIOD;};        //same in all hardware
static constexpr uint16_t       DIGITAL_OUTPUT_5_PIN()    {return GPIO_PIN_11;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_6_PORT()   {return GPIOG;};
static constexpr uint16_t       DIGITAL_OUTPUT_6_PIN()    {return GPIO_PIN_4;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_7_PORT()   {return GPIOG;};        //on advanced i/o only (not on ctlBoard)
static constexpr uint16_t       DIGITAL_OUTPUT_7_PIN()    {return GPIO_PIN_8;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_8_PORT()   {return GPIOD;};        //v1.2 only (bean drop reverse)
static constexpr uint16_t       DIGITAL_OUTPUT_8_PIN()    {return GPIO_PIN_7;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_9_PORT()   {return GPIOF;};        //same in all hardware
static constexpr uint16_t       DIGITAL_OUTPUT_9_PIN()    {return GPIO_PIN_12;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_10_PORT()  {return GPIOF;};        //ctlBoard: non-existent, renamed to Dout27 - PF13
static constexpr uint16_t       DIGITAL_OUTPUT_10_PIN()   {return GPIO_PIN_13;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_11_PORT()  {return GPIOF;};        //ctlBoard: non-existent, renamed to Dout28 - PF14
static constexpr uint16_t       DIGITAL_OUTPUT_11_PIN()   {return GPIO_PIN_14;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_12_PORT()  {return GPIOE;};        //ctlBoard: non-existent, renamed to ST_SOL5 
static constexpr uint16_t       DIGITAL_OUTPUT_12_PIN()   {return GPIO_PIN_12;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_13_PORT()  {return Config::ctlBdDplus() ? nullptr : GPIOE;};        //ctlBoard: non-existent, renamed to LED3
static constexpr uint16_t       DIGITAL_OUTPUT_13_PIN()   {return Config::aioGplus() ? GPIO_PIN_10 : GPIO_PIN_14;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_14_PORT()  {return GPIOE;};        //same in all hardware
static constexpr uint16_t       DIGITAL_OUTPUT_14_PIN()   {return GPIO_PIN_15;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_16_PORT()  {return GPIOG;};        //same in all hardware
static constexpr uint16_t       DIGITAL_OUTPUT_16_PIN()   {return GPIO_PIN_2;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_17_PORT()  {return GPIOG;};        //same in all hardware
static constexpr uint16_t       DIGITAL_OUTPUT_17_PIN()   {return GPIO_PIN_3;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_18_PORT()  {return GPIOG;};        //unusable! Nucleo USB power enable
static constexpr uint16_t       DIGITAL_OUTPUT_18_PIN()   {return GPIO_PIN_6;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_19_PORT()  {return GPIOG;};        //unusable! Nucleo USB OC detect
static constexpr uint16_t       DIGITAL_OUTPUT_19_PIN()   {return GPIO_PIN_7;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_20_PORT()  {return GPIOG;};        //A I/O rev E+; repurposed on ctlBoard ST_BDS
static constexpr uint16_t       DIGITAL_OUTPUT_20_PIN()   {return GPIO_PIN_12;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_21_PORT()  {return GPIOG;};        //A I/O rev E+; repurposed on ctlBoard ST_PNS
static constexpr uint16_t       DIGITAL_OUTPUT_21_PIN()   {return GPIO_PIN_14;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_22_PORT()  {return GPIOG;};        //A I/O rev E+; unused on ctlBoard 
static constexpr uint16_t       DIGITAL_OUTPUT_22_PIN()   {return GPIO_PIN_15;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_23_PORT()  {return GPIOG;};        //A I/O rev E+; repurposed on ctlBoard ST_BXC
static constexpr uint16_t       DIGITAL_OUTPUT_23_PIN()   {return GPIO_PIN_10;};

static constexpr GPIO_TypeDef*  USB_HUB_RESET_PORT()      {return GPIOA;};
static constexpr uint16_t       USB_HUB_RESET_PIN()       {return GPIO_PIN_15;};

// DOUT23 last on A I/O rev E, below introduced in rev G, 

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_24_PORT()  {return GPIOB;};        //DOUT24_SOL
static constexpr uint16_t       DIGITAL_OUTPUT_24_PIN()   {return GPIO_PIN_11;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_25_PORT()  {return GPIOB;};        //DOUT25_SOL
static constexpr uint16_t       DIGITAL_OUTPUT_25_PIN()   {return GPIO_PIN_12;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_26_PORT()  {return Config::ctlBdDplus() ? GPIOE       : GPIOB;};        //DOUT26_SOL
static constexpr uint16_t       DIGITAL_OUTPUT_26_PIN()   {return Config::ctlBdDplus() ? GPIO_PIN_12 : GPIO_PIN_13;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_27_PORT()  {return GPIOB;};        //DOUT27_SOL, ctlBoard as TIM12_CH1
static constexpr uint16_t       DIGITAL_OUTPUT_27_PIN()   {return GPIO_PIN_14;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_28_PORT()  {return Config::ctlBoard() ? GPIOF       : GPIOB;};        //DOUT28_SOL, ctlBoard as TIM12_CH2
static constexpr uint16_t       DIGITAL_OUTPUT_28_PIN()   {return Config::ctlBoard() ? GPIO_PIN_14 : GPIO_PIN_15;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_29_PORT()  {return GPIOA;};        //DOUT29_SOL
static constexpr uint16_t       DIGITAL_OUTPUT_29_PIN()   {return GPIO_PIN_4;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_30_PORT()  {return GPIOA;};        //DOUT30_SOL
static constexpr uint16_t       DIGITAL_OUTPUT_30_PIN()   {return GPIO_PIN_5;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_31_PORT()  {return Config::ctlBdDplus() ? GPIOF      : GPIOA;};        //DOUT31_SOL
static constexpr uint16_t       DIGITAL_OUTPUT_31_PIN()   {return Config::ctlBdDplus() ? GPIO_PIN_3 : GPIO_PIN_7;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_32_PORT()  {return GPIOG;};        //DOUT32_SOL
static constexpr uint16_t       DIGITAL_OUTPUT_32_PIN()   {return GPIO_PIN_15;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_33_PORT()  {return GPIOB;};        //DOUT33_SOL
static constexpr uint16_t       DIGITAL_OUTPUT_33_PIN()   {return GPIO_PIN_1;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_34_PORT()  {return GPIOE;};        //DOUT34_SOL
static constexpr uint16_t       DIGITAL_OUTPUT_34_PIN()   {return GPIO_PIN_14;};

static constexpr GPIO_TypeDef*  DIGITAL_OUTPUT_35_PORT()  {return GPIOD;};        //duplicate of DOUT4, no reason for rename
static constexpr uint16_t       DIGITAL_OUTPUT_35_PIN()   {return GPIO_PIN_10;};


static constexpr GPIO_TypeDef*  DIGITAL_OUT_TIM4_CH1_PORT() {return GPIOD;};
static constexpr uint16_t       DIGITAL_OUT_TIM4_CH1_PIN()  {return GPIO_PIN_12;};

static constexpr GPIO_TypeDef*  DIGITAL_OUT_TIM4_CH2_PORT() {return GPIOD;};
static constexpr uint16_t       DIGITAL_OUT_TIM4_CH2_PIN()  {return GPIO_PIN_13;};

static constexpr GPIO_TypeDef*  DIGITAL_OUT_TIM4_CH3_PORT() {return GPIOD;};
static constexpr uint16_t       DIGITAL_OUT_TIM4_CH3_PIN()  {return GPIO_PIN_14;};

static constexpr GPIO_TypeDef*  DIGITAL_OUT_TIM4_CH4_PORT() {return GPIOD;};
static constexpr uint16_t       DIGITAL_OUT_TIM4_CH4_PIN()  {return GPIO_PIN_15;};

// These are only in v1.x, i.e., original glue & A I/O boards
static constexpr GPIO_TypeDef*  COMM_DRV_ENA6_PORT()      {return GPIOC;};
static constexpr uint16_t       COMM_DRV_ENA6_PIN()       {return GPIO_PIN_2;};

// Disable rx is only in V2, v1.x tied enable to both txEnable & rxDisable
static constexpr GPIO_TypeDef*  COMM_DRV_ENA7_PORT()      {return GPIOC;};
static constexpr uint16_t       COMM_DRV_ENA7_PIN()       {return GPIO_PIN_0;};
static constexpr GPIO_TypeDef*  COMM_DRV_RD7_PORT()       {return GPIOF;};                //Receiver Disable
static constexpr uint16_t       COMM_DRV_RD7_PIN()        {return GPIO_PIN_11;};

// Disable rx is only in V2, v1.x tied enable to both txEnable & rxDisable
static constexpr GPIO_TypeDef*  COMM_DRV_ENA8_PORT()      {return GPIOC;};
static constexpr uint16_t       COMM_DRV_ENA8_PIN()       {return GPIO_PIN_3;};
static constexpr GPIO_TypeDef*  COMM_DRV_RD8_PORT()       {return Config::ctlBoard() ? GPIOD       : GPIOC;};                //Receiver Disable
static constexpr uint16_t       COMM_DRV_RD8_PIN()        {return Config::ctlBoard() ? GPIO_PIN_13 : GPIO_PIN_4;};


// These definitions were for heaters on the original P series using the D&K "Glue Board"
// The pins are not used as heaster drivers in any production roasters, v1 or v2
// Commented to reduce confusion when checking the usage of a pin
//static constexpr GPIO_TypeDef*  CAT_HEATER_PORT()         {return GPIOG;};
//static constexpr uint16_t       CAT_HEATER_PIN()          {return GPIO_PIN_4;};
//static constexpr GPIO_TypeDef*  AUX_HEATER_PORT()         {return GPIOG;};
//static constexpr uint16_t       AUX_HEATER_PIN()          {return GPIO_PIN_8;};

//
// The _AIO_ in these definnitions was to distinguish between the D&K Glue Board and the AIO
// board. So far these have been used in all produciton roasters with AIO and Control boards
// SOOOO, removing the _AIO from these defininitions to avoid future confusion
static constexpr GPIO_TypeDef*  DRUM_HEATER_PORT()        {return DIGITAL_OUT_TIM4_CH2_PORT();};
static constexpr uint16_t       DRUM_HEATER_PIN()         {return DIGITAL_OUT_TIM4_CH2_PIN();};
static constexpr GPIO_TypeDef*  CAT_HEATER_PORT()         {return DIGITAL_OUT_TIM4_CH3_PORT();};
static constexpr uint16_t       CAT_HEATER_PIN()          {return DIGITAL_OUT_TIM4_CH3_PIN();};
static constexpr GPIO_TypeDef*  AUX_HEATER_PORT()         {return DIGITAL_OUT_TIM4_CH4_PORT();};
static constexpr uint16_t       AUX_HEATER_PIN()          {return DIGITAL_OUT_TIM4_CH4_PIN();};

static constexpr GPIO_TypeDef*  DEBUG_LED_PORT()          {return GPIOB;};
static constexpr uint16_t       DEBUG_LED_PIN()           {return GPIO_PIN_0;};
static constexpr GPIO_TypeDef*  COOL_LED_PORT()           {return GPIOF;};
static constexpr uint16_t       COOL_LED_PIN()            {return GPIO_PIN_15;};
static constexpr GPIO_TypeDef*  ROAST_LED_PORT()          {return GPIOE;};
static constexpr uint16_t       ROAST_LED_PIN()           {return GPIO_PIN_13;};
static constexpr GPIO_TypeDef*  READY_LED_PORT()          {return GPIOB;};
static constexpr uint16_t       READY_LED_PIN()           {return GPIO_PIN_9;};
static constexpr GPIO_TypeDef*  POWER_LED_PORT()          {return GPIOB;};
static constexpr uint16_t       POWER_LED_PIN()           {return GPIO_PIN_8;};
static constexpr GPIO_TypeDef*  ERROR_LED_PORT()          {return Config::ctlBdDplus() ? GPIOA      : GPIOC;};
static constexpr uint16_t       ERROR_LED_PIN()           {return Config::ctlBdDplus() ? GPIO_PIN_0 : GPIO_PIN_5;};

static constexpr GPIO_TypeDef*  SN_WC_PORT()              {return GPIOG;};
static constexpr uint16_t       SN_WC_PIN()               {return GPIO_PIN_11;};

static constexpr GPIO_TypeDef*  BD_ENABLE_1P3_PORT()      {return GPIOE;};
static constexpr uint16_t       BD_ENABLE_1P3_PIN()       {return GPIO_PIN_6;};

static constexpr GPIO_TypeDef*  TEST_SYNC_PORT()          {return Config::ctlBdDplus() ? GPIOG       : GPIOE;};
static constexpr uint16_t       TEST_SYNC_PIN()           {return Config::ctlBdDplus() ? GPIO_PIN_9  : GPIO_PIN_14;};

static constexpr GPIO_TypeDef*  SERIAL_EEPROM_PORT()      {return Config::ctlBdDplus() ? GPIOD       : GPIOG;};
static constexpr uint16_t       SERIAL_EEPROM_PIN()       {return Config::ctlBdDplus() ? GPIO_PIN_12 : GPIO_PIN_11;};

static constexpr GPIO_TypeDef*  DEBUG_SYNC_PORT()         {return GPIOC;};
static constexpr uint16_t       DEBUG_SYNC_PIN()          {return GPIO_PIN_2;};
//
// Alternative Functions
//
//       I2C1 Control Board Only
#define I2C1_SCL_PORT_CLK_ENABLE    __HAL_RCC_GPIOB_CLK_ENABLE
static constexpr uint16_t       I2C1_SCL_PIN()            {return GPIO_PIN_6;};
static constexpr GPIO_TypeDef*  I2C1_SCL_PORT()           {return GPIOB;};
#define I2C1_SDA_PORT_CLK_ENABLE    __HAL_RCC_GPIOB_CLK_ENABLE
static constexpr uint16_t       I2C1_SDA_PIN()            {return GPIO_PIN_7;};
static constexpr GPIO_TypeDef*  I2C1_SDA_PORT()           {return GPIOB;};
#define I2C1_CLK_ENABLE             __HAL_RCC_I2C1_CLK_ENABLE

//       I2C2
#define I2C2_SCL_PORT_CLK_ENABLE    __HAL_RCC_GPIOF_CLK_ENABLE
static constexpr uint16_t       I2C2_SCL_PIN()            {return GPIO_PIN_1;};
static constexpr GPIO_TypeDef*  I2C2_SCL_PORT()           {return GPIOF;};
#define I2C2_SDA_PORT_CLK_ENABLE    __HAL_RCC_GPIOF_CLK_ENABLE
static constexpr uint16_t       I2C2_SDA_PIN()            {return GPIO_PIN_0;};
static constexpr GPIO_TypeDef*  I2C2_SDA_PORT()           {return GPIOF;};
#define I2C2_CLK_ENABLE             __HAL_RCC_I2C2_CLK_ENABLE

//       I2C3 Control Board Only
#define I2C3_SCL_PORT_CLK_ENABLE    __HAL_RCC_GPIOA_CLK_ENABLE
static constexpr uint16_t       I2C3_SCL_PIN()            {return GPIO_PIN_8;};
static constexpr GPIO_TypeDef*  I2C3_SCL_PORT()           {return GPIOA;};
#define I2C3_SDA_PORT_CLK_ENABLE    __HAL_RCC_GPIOC_CLK_ENABLE
static constexpr uint16_t       I2C3_SDA_PIN()            {return GPIO_PIN_9;};
static constexpr GPIO_TypeDef*  I2C3_SDA_PORT()           {return GPIOC;};
#define I2C3_CLK_ENABLE             __HAL_RCC_I2C3_CLK_ENABLE

//  EndGpioDefs
//
//  PWM outputs
//

// This is not really the period, it is the number of counts
// when a counter reload occurs. The period is:
//  90MHz / (prescaler + 1) / (TIMx_PWM_PERIOD + 1)

static const unsigned int   TIM2_PWM_PERIOD         {1000};
static const unsigned int   TIM2_PWM_PRESCALER_MOD  {4};
static const unsigned int   TIM3_PWM_PERIOD         {5625};
static const unsigned int   TIM3_PWM_PRESCALER_MOD  {16};
static const unsigned int   TIM4_PWM_PERIOD         {10000};
static const unsigned int   TIM4_PWM_PRESCALER_MOD  {15000};

// Note TIM9 is on APB2 which has 180MHz clock, set for 1kHz
static const unsigned int   TIM9_PWM_PERIOD         {1099};
static const unsigned int   TIM9_PWM_PRESCALER_MOD  {8};
//
//  timers
//

static const unsigned int DELAY_TIMER_FREQ_HZ {1000000};

// I2C2 Bus Nodes
    static const uint8_t              I2C2NODE_VREG     {(0x38<<1)};
    static const uint8_t              I2C2NODE_TEMP     {(0x48<<1)}; // deprecated
    static const uint8_t              I2C2NODE_X60      {(0x60<<1)}; // Change to just the address for these two since there
    static const uint8_t              I2C2NODE_X67      {(0X67<<1)}; //    usage varies

    static const uint8_t              I2C3NODE_VREG     {(0x38<<1)};

    static const uint8_t              I2C2NODE_IOX      {(0x22<<1)}; // 16 bit IO eXpander
