#ifndef TI_SPI_CHIP_H
#define TI_SPI_CHIP_H

#include <cstdint>
#include "stm32f4xx_hal.h"


class TI_SPI_Chip {

public:

    //note: accessing member functions with uninitialized object may cause undefined behavior
    //initialization flag could guard against this.
    TI_SPI_Chip(){};
    //leave pin initialization external to this class, can encapsulate later 
    TI_SPI_Chip(
              SPI_HandleTypeDef *SPI_handle, 
              GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin);

    TI_SPI_Chip(
              //SPI_port is SPI1, SPI2, SPI3, etc. not a full spi handle object
              //this constructor creates the spi handle object
              SPI_TypeDef  *SPI_Port, 
              GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
              GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
              GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
              GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
              GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin); 

    // init() configures pins and SPI port when empty constructor is used
    void init(
          SPI_HandleTypeDef *SPI_handle_arg,  
          GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
          GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
          GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
          GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
          GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin);

    void init(
          SPI_TypeDef  *SPI_Port, 
          GPIO_TypeDef *CS_GPIO_Port, uint16_t CS_Pin,
          GPIO_TypeDef *nSleep_GPIO_Port, uint16_t nSleep_Pin, 
          GPIO_TypeDef *MODE_GPIO_Port, uint16_t MODE_Pin,
          GPIO_TypeDef *EN_GPIO_Port, uint16_t EN_Pin,
          GPIO_TypeDef *nFault_GPIO_Port, uint16_t nFault_Pin); 

    void setCsActiveLow(bool csActiveLow){ _csActiveLow = csActiveLow; };

    virtual void configurePins();
    virtual void configureSPI();
    virtual void setSpiPhaseAndPol(){};

    /// Reads the register at the given address and returns its raw value.
    uint8_t readReg(uint8_t address);
    /// Reads the register at the given address and returns its raw value.
    // uint8_t readReg(RegAddress address){ return readReg((uint8_t)address); };
    /// Writes the specified value to a register.
    uint8_t writeReg(uint8_t address, uint8_t value);
    /// Writes the specified value to a register.
    // uint8_t writeReg(RegAddress address, uint8_t value) { writeReg((uint8_t)address, value); };

    SPI_HandleTypeDef *SPI_handle;

    /// The status reported by the driver during the last read or write.  This
    /// status is the same as that which would be returned by reading the FAULT
    /// register with DRV8462::readFault(), except the upper two bits are always
    /// 1.
    uint8_t lastStatus = 0;

    struct pin {
      GPIO_TypeDef *port;
      uint16_t pin;
    };

    struct TI_SPI_other_pins_list {
      pin chipSelect;
      pin nSleep;
      pin mode;
      pin enable;
      pin nFault;
      pin step;
    };

    TI_SPI_other_pins_list pinList;

protected:
    // spi object declared here to avoid dynamic allocation, only used with port based constructor
    // normally accessed through public SPI_handle pointer
    SPI_HandleTypeDef m_spiObject;

    uint16_t transfer(uint16_t value);
    void selectChip();
    void deselectChip();

private:
    //chip select active high or low
    bool _csActiveLow = true;
    // //clk polarity 0 or 1
    // bool _clkPolarity = false;
    // //clk phase 0 or 1
    // bool _clkPhase = false;
};

#endif //TI_SPI_CHIP_H
