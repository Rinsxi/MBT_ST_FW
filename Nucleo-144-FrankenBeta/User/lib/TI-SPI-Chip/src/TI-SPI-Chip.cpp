#include "TI-SPI-Chip.h"
// #include "DRV8462-STM32F429-pin-configs.h"
#include "stm32f4xx_hal_gpio.h"
//use conf file to include necessary HAL libraries


TI_SPI_Chip::TI_SPI_Chip(SPI_HandleTypeDef *SPI_handle_arg, GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin)
{
    pinList.chipSelect.port = CS_GPIO_Port;
    pinList.chipSelect.pin  = CS_Pin;
    SPI_handle        = SPI_handle_arg;
}


TI_SPI_Chip::TI_SPI_Chip(
          SPI_TypeDef  *SPI_Port, 
          GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
          GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
          GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
          GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
          GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin)
{
  SPI_handle = &m_spiObject;
  SPI_handle->Instance = SPI_Port;

  pinList.chipSelect.port = CS_GPIO_Port;
  pinList.chipSelect.pin  = CS_Pin;

  pinList.nSleep.port = nSleep_GPIO_Port;
  pinList.nSleep.pin  = nSleep_Pin;

  pinList.mode.port = MODE_GPIO_Port;
  pinList.mode.pin  = MODE_Pin;

  pinList.enable.port = EN_GPIO_Port;
  pinList.enable.pin  = EN_Pin;

  pinList.nFault.port = nFault_GPIO_Port;
  pinList.nFault.pin  = nFault_Pin;

  configurePins();
}

// initialize driver with existing configured SPI port
void TI_SPI_Chip::init(
                      SPI_HandleTypeDef *SPI_handle_arg,  
                      GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
                      GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
                      GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
                      GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
                      GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin)
{
  pinList.chipSelect.port = CS_GPIO_Port;
  pinList.chipSelect.pin  = CS_Pin;

  pinList.nSleep.port = nSleep_GPIO_Port;
  pinList.nSleep.pin  = nSleep_Pin;

  pinList.mode.port = MODE_GPIO_Port;
  pinList.mode.pin  = MODE_Pin;

  pinList.enable.port = EN_GPIO_Port;
  pinList.enable.pin  = EN_Pin;

  pinList.nFault.port = nFault_GPIO_Port;
  pinList.nFault.pin  = nFault_Pin;

  SPI_handle        = SPI_handle_arg;

  configurePins();


}


void TI_SPI_Chip::init(
          SPI_TypeDef  *SPI_Port, 
          GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
          GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
          GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
          GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
          GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin)
{

  SPI_handle = &m_spiObject;
  SPI_handle->Instance = SPI_Port;
  // m_spiObject.Instance = SPI_Port;

  pinList.chipSelect.port = CS_GPIO_Port;
  pinList.chipSelect.pin  = CS_Pin;

  pinList.nSleep.port = nSleep_GPIO_Port;
  pinList.nSleep.pin  = nSleep_Pin;

  pinList.mode.port = MODE_GPIO_Port;
  pinList.mode.pin  = MODE_Pin;

  pinList.enable.port = EN_GPIO_Port;
  pinList.enable.pin  = EN_Pin;

  pinList.nFault.port = nFault_GPIO_Port;
  pinList.nFault.pin  = nFault_Pin;

  configurePins();
  configureSPI();
}


void TI_SPI_Chip::configurePins(){

}


void TI_SPI_Chip::configureSPI(){
 
  // SPI_handle->Init.Mode = SPI_MODE_MASTER;
  // SPI_handle->Init.Direction = SPI_DIRECTION_2LINES;
  // SPI_handle->Init.DataSize = SPI_DATASIZE_16BIT;
  // SPI_handle->Init.CLKPolarity = SPI_POLARITY_LOW;
  // SPI_handle->Init.CLKPhase = SPI_PHASE_2EDGE;
  // SPI_handle->Init.NSS = SPI_NSS_HARD_OUTPUT;
  // SPI_handle->Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  // SPI_handle->Init.FirstBit = SPI_FIRSTBIT_MSB;
  // SPI_handle->Init.TIMode = SPI_TIMODE_DISABLE;
  // SPI_handle->Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  // SPI_handle->Init.CRCPolynomial = 10;
  // if (DRV8462_HAL_SPI_Init(&m_spiObject) != HAL_OK)
  // {
  //   LOG("spi init error\n");
  //
  //   // Error_Handler();
  // }
}
/// Reads the register at the given address and returns its raw value.

uint8_t TI_SPI_Chip::readReg(uint8_t address)
{
  // Master out / DRV8462 in: First byte contains read/write bit and register
  // address; second byte is unused.
  // Master in / DRV8462 out: First byte contains status; second byte
  // contains data in register being read.
  // HAL_Delay(100);
  selectChip();
  static const uint8_t READ_BIT = 0b01000000;
/*   static const uint8_t FRAME_BIT = 1 << 7; */
  uint16_t result = transfer((READ_BIT | (address & 0b111111)) << 8);
  lastStatus = result >> 8;

  uint8_t data = result & 0xFF;
  deselectChip();
  // LOG("readReg result: 0x%x", result);
  
  return data;
}


uint8_t TI_SPI_Chip::writeReg(uint8_t address, uint8_t value){
    // Master out / DRV8462 in: First byte contains read/write bit and register
    // address; second byte contains data to write to register.
    // Master in / DRV8462 out: First byte contains status; second byte
    // contains old (existing) data in register being written to.

    selectChip();
    uint16_t result = transfer(((address & 0b111111) << 8) | value);
    lastStatus = result >> 8;

    uint8_t oldData = result & 0xFF;
    // The CS line must go low after writing for the value to actually take
    // effect.
    deselectChip();
    // LOG("writeReg result: 0x%x", result);
    return oldData;
}

// private functions

uint16_t TI_SPI_Chip::transfer(uint16_t value) {
  // uint8_t txData[] = {value};
  // uint16_t * rxData;
  // HAL_SPI_TransmitReceive(SPI_handle, (uint8_t *)&value, (uint8_t *)rxData, 2, 100);

  
  uint8_t txData[] = {static_cast<uint8_t>(value & 0xFF),static_cast<uint8_t>(value >> 8)};
  uint8_t rxData[] = {0, 0};
  HAL_SPI_TransmitReceive(SPI_handle, txData, rxData, 1, 100);
  uint16_t result = (rxData[1] << 8) | rxData[0];
  return result;
}


void TI_SPI_Chip::selectChip() {
  setSpiPhaseAndPol();
  _csActiveLow ? HAL_GPIO_WritePin(pinList.chipSelect.port, pinList.chipSelect.pin, GPIO_PIN_RESET) : HAL_GPIO_WritePin(pinList.chipSelect.port, pinList.chipSelect.pin, GPIO_PIN_SET);
  // HAL_GPIO_WritePin(pinList.chipSelect.port, pinList.chipSelect.pin, GPIO_PIN_RESET);
  // HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET); 
}

void TI_SPI_Chip::deselectChip() {
  _csActiveLow ? HAL_GPIO_WritePin(pinList.chipSelect.port, pinList.chipSelect.pin, GPIO_PIN_SET) : HAL_GPIO_WritePin(pinList.chipSelect.port, pinList.chipSelect.pin, GPIO_PIN_RESET);
  // HAL_GPIO_WritePin(pinList.chipSelect.port, pinList.chipSelect.pin, GPIO_PIN_SET);
  // HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET); 
}
