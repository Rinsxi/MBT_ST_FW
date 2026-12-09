#include "tempSensor.h"


// This could be in the derivatives, but this makes
// sure they are at least defined
// Only used in V1
TempSensor::Name  TempSensor::TEMP_CAT1_OUT       {UNKNOWN};
TempSensor::Name  TempSensor::TEMP_DROP_ACTUATOR  {UNKNOWN};

// These is required to be defined in all versions
TempSensor::Name  TempSensor::TEMP_CAT_SERVO_TC   {UNKNOWN};
TempSensor::Name  TempSensor::SIZE_TEMP_ARRAY     {TempSensor::Name(0)};
TempSensor::Name  TempSensor::NUM_TEMP_INPUTS  =  Config::pyra()
                                                  ? Name(0)     // let V2 count them
                                                  : Name(8)     // V1 needs this before
                                                  ;
TempSensor::Name  TempSensor::NUM_LOG_INPUTS      {MAX_LOG_INPUTS};

char *  TempSensor::tcStr[]   {""};
bool    TempSensor::tcConf[]  {false};

TempSensor::TempSensor(Name const name) :
  _name(name)
{
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_INLET)]             =   "";//unused and string is remapped to Blower
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_FRONT_BEAN_PROBE)]  =   "BeanFr ";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_BYPASS_EXIT)]       =   "BypExit";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_HEATER_OUT)]        =   "HtrOut";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_BLWR_INLT)]         =   "Inlet";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_CAT2_OUT)]          =   "CatOut";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_DRUM_SKIN_BOTTOM)]  =   "DrumBtm";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_CAT1_OUT)]          =   "CatOut";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_DROP_ACTUATOR)]     =   "DropAct";
  tcStr[static_cast<uint16_t>(TempSensor::Unused1)]                =   "Unused1";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_BEAN_COOLER)]       =   "BnCoolr";
  tcStr[static_cast<uint16_t>(TempSensor::Unused2)]                =   "Unused2";
  tcStr[static_cast<uint16_t>(TempSensor::Unused3)]                =   "Unused3";
  tcStr[static_cast<uint16_t>(TempSensor::Unused4)]                =   "Unused4";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_TC2_6)]             =   "TC2:6";
  tcStr[static_cast<uint16_t>(TempSensor::TEMP_TC2_7)]             =   "TC2:7";
  tcStr[static_cast<uint16_t>(TempSensor::UNKNOWN)]                =   "Unknown";

  tcConf[static_cast<uint16_t>(TempSensor::TEMP_FRONT_BEAN_PROBE)] = true;
  tcConf[static_cast<uint16_t>(TempSensor::TEMP_DRUM_SKIN_BOTTOM)] = true;
};

EventID TempSensor::tcId[] = {
    EventID::Log,        // TC00 -- unmmaped
    EventID::BeanFrTC,   // TC01
    EventID::BypassTC,   // TC02
    EventID::HtrOutTC,   // TC03
    EventID::InletTC,    // TC04
    EventID::CatTC,      // TC05
    EventID::DrumBtmTC,  // TC06
    EventID::TC7op,      // TC07
    EventID::TC8op,      // TC08
    EventID::TC9op,      // TC09
    EventID::TC10op,     // TC10
    EventID::BnCoolrTC,  // TC11
};

