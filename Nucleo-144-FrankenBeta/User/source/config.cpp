#include "config.h"
#include "nvStore.h"
#include <array>     // for std::array
#include <cstdint>
#include <utility>   // for std::index_sequence

char              Config::_snStr[]    {'\0'};
char              Config::_nameStr[]  {'\0'};
Config::MODEL     Config::_id         {ModelUnknown};
char const        Config::_bwconfig[]         {BWCONFIG};     
Config::BOARD_REV Config::_boardRev;
char              *Config::_boardRevStr = nullptr;
size_t            Config::_snBlock    {_legacySnBlock} ;

Config::SERIES    Config::_series       {UnknownSeries};
Config::SERIES    Config::_configSeries {UnknownSeries};
unsigned int      Config::_number;

Config::Config() 
{
  init();
};

// Initialize the serial number and series, including the strings
void
Config::init(){
  SERIES        series;
  unsigned int  number;
  MODEL         id;

  
  bool isLocked     = false;
  bool useConfig    = false;

  // Initialize _snBlock to point to the lowest block, but rules
  // after that are just like before....
  _findActiveBlock();
  if( extractNameSnFromConfig(series, number, id) ){
    isLocked = false;
    OtpFlash::lock(_snBlock, isLocked );
    if( isLocked ){
      //OTP is valid (isLocked), so masquerade as the firmware suggests
      _series   = series;
      _number   = number;
      _id       = id;
      useConfig = true;
    }else{
      //flash not valid and we have valid config, so write flash
      _writeFlash(series, number, false);
    }
  }else{
    // This gets us a series with no number for NOSN testing
    if( (series < numSeries) && (series != UnknownSeries) ){
      _series = series;
      _number = number;
      _id     = id;
    }
  }
  if(!useConfig){
    // If not using named build, then we must use otp identity, if it
    // is valid
    isLocked = false;
    OtpFlash::lock(_snBlock, isLocked );
    if( !isLocked || (isLocked && !extractNameSnFromFlash(_series, _number, _id))){
      strcpy(_snStr, "noSN!" );
      strcpy(_nameStr, "noName!");
    }
  }
}


// Extract the roaster name and serial number from build configuration
bool
Config::extractNameSnFromConfig(SERIES &series, unsigned int &number,
    MODEL &id){
  bool valid = true;
  _snStr[0] = {'\0'};
  char *str = (char *)_bwconfig;
  number = 0;
  const char prefix[] = "RC_";
  if( (strlen(str) >= strlen(prefix)) && (strncmp(prefix, str, strlen(prefix)) == 0) ){
    // if RC_ starts the string, then next character is the roast type
    // else it is the first character
    str +=3;
  }
  // Prefix preceeds the number
  // We never want to write a Universal series config to flash
  series = strToSeries(str);
  _configSeries = series;     // save for pyra()
  if(   UnknownSeries   == series
    ||  UniversalSeries == series
    ){
    valid = false;
  }
  // get to the end of the alpha numeric
  while( isalpha(*str) ){
    str++;
  }
  valid = valid && isdigit(*str);
  if(valid){
    number = (unsigned int)strtol( str, NULL, 10 );
    _serialNumberStr(_snStr, series, number);
    _commonNameStr(_nameStr, series, number);
  }else{
    number = 0;
    // If there is no SN, then we need this to be Q series
    // for proper functioning of the panel test
    series = Qseries;
    snprintf(_snStr, sizeof(_snStr), "noSN!" );
    snprintf(_nameStr, sizeof(_nameStr), "noName!");
  }
  id = _computeID( series, number );
  return valid;
}

bool
Config::_writeFlash(SERIES const series, unsigned int const number, bool const unconditional){
  bool retVal = false;
  char buf[32] = {'\0'};  // null fill the buffer
  if(series == UnknownSeries){
    // must have known series to write flash!!!
    return retVal;
  }
  if(unconditional){
    // must write flash or it is an error
    _findActiveBlock();
    if( 0 == _snBlock ){
      return false;
    }
    _snBlock--; // get to the available block
  }

  snprintf(buf, sizeof(buf), "%2d %1d", int(series), number );
  OtpFlash  flash(false);
  OtpFlash::Error error = flash.write( _snBlock, buf, strlen(buf) + 1 );
  if( OtpFlash::NO_ERROR == error ){
    error = flash.lock(_snBlock);
  }
  retVal = OtpFlash::NO_ERROR == error;
  return retVal;
}

bool
Config::extractNameSnFromFlash(SERIES &series, unsigned int &number,
    MODEL &id){
  bool isLocked = false;
  OtpFlash::lock(_snBlock, isLocked );
  if( !isLocked ){
    return false;
  }

  unsigned char *ptr = NULL;
  OtpFlash::Error error = OtpFlash::NO_ERROR;
  
  error = OtpFlash::read( _snBlock, &ptr );
  if( OtpFlash::NO_ERROR != error){
    return false;
  }

  char *endPtr;
  SERIES tmp_series = SERIES(strtol((char*)ptr, &endPtr, 10));

  if(!isspace(*endPtr)){
    return false;
  }
  series = tmp_series;
  number = (unsigned int)strtol(endPtr, NULL, 10 );
  id = _computeID( series, number );
  _serialNumberStr(_snStr, series, number);
  _commonNameStr(_nameStr, series, number);

  return true;
}


Config::SERIES
Config::strToSeries(char const *const str ){
  SERIES  s;
//  size_t  len = 0;
  char    *seriesPtr;

//  while( isalpha( *(str + len)) ){
//    len++;
//  }
  
  for(s = LastSeries; ; s = SERIES(int(s)-1)){
    seriesPtr = seriesStr(s);
//    if( strncmp( seriesPtr, str, len ) == 0 && len == strlen(seriesPtr)){
    if( strncmp( seriesPtr, str, strlen(seriesPtr) ) == 0 ){
      break;
    } if( s == FirstSeries ){
      break;
    }
  }
  return numSeries == s ? UnknownSeries : s;
}

// Helper function to get board revision string
static constexpr const char* getBoardRevStr(Config::BOARD_REV rev) {
  switch(rev) {
    case Config::AIO_C_1:         return "AIO_C-1";
    case Config::AIO_E_1:         return "AIO_E-1";
    case Config::AIO_F_1:         return "AIO_F-1";
    case Config::AIO_G_1:         return "AIO_G-1";
    case Config::AIO_I_2:         return "AIO_I-2";
    case Config::CTL_B_1:         return "CTL_B-1";
    case Config::AIO_I_5:         return "AIO_I-5";
    case Config::CTL_D_B:         return "CTL_D_B";
    case Config::CTL_D_E:         return "CTL_D_E";
    case Config::CTL_D_E1F2:      return "CTL_D_E1F2";
    case Config::PYRA_EVT:        return "PYRA_EVT";
    case Config::MAIN_BD_A1:      return "SR1_MAIN_BD_A1";
    case Config::MAIN_BD_C1:      return "SR1_MAIN_BD_C1";
    case Config::MAIN_BD_D:       return "SR1_MAIN_BD_D";
    case Config::MAIN_BD_E:       return "SR1_MAIN_BD_E";
    case Config::MAIN_BD_E3:      return "SR1_MAIN_BD_E3";
    case Config::MAIN_BD_F:       return "SR1_MAIN_BD_F";
    case Config::MAIN_BD_Future1: return "Unknown1";
    case Config::MAIN_BD_Future2: return "Unknown2";
    case Config::COMBO_BD_1:      return "COMBO_BD_1";
    case Config::COMBO_BD_2:      return "COMBO_BD_2";
    case Config::LastBoardPlus1:  return nullptr;
    case Config::UNKNOWN_PCBA:    return "Unknown";
    default:                      return nullptr;
  }
}

// Helper to create board revision table at compile-time
template<size_t... Is>
constexpr auto makeBoardRevTable(std::index_sequence<Is...>) {
  return std::array<const char*, sizeof...(Is)>{
    getBoardRevStr(static_cast<Config::BOARD_REV>(Is))...
  };
}

// Number of entries needed for the table
static constexpr size_t BOARD_REV_TABLE_SIZE = Config::UNKNOWN_PCBA + 1;

static constexpr auto boardRevTableArray = makeBoardRevTable(
  std::make_index_sequence<BOARD_REV_TABLE_SIZE>{}
);

static char const * const * _boardRevTable = boardRevTableArray.data();
void
Config::boardRev(int const r){
  int hardwareJumpers = r;
  if( (hardwareJumpers >= AIO_CTL_FIRST )
      && (hardwareJumpers < AIO_CTL_LAST_PLUS1) ){
    _boardRev = BOARD_REV(hardwareJumpers);
  }
  else
  {
    if( (hardwareJumpers >= SR1_BD_FIRST)
      && (hardwareJumpers <= SR1_BD_LAST) )
    {
      _boardRev = BOARD_REV(hardwareJumpers);
    }
    else if( pyraHW() )
    {
      _boardRev = PYRA_EVT;
    }
    else
    {
      // This is the case where the I2C did not give us any information, so need to look
      // to the SeriesID to infer the board revison
      switch (_series){
        case Qseries:
        case QseriesProto:
          _boardRev = AIO_E_1;  // Likely to be a rev E with no I2C rework
          break;
        case Nseries:
        case Mseries:
        case UniversalSeries:
          _boardRev = AIO_C_1;  
          break;
        default:                // Default any unknown series to M/N and a rev C-1 board
          _boardRev = UNKNOWN_PCBA;
      }
    }
  }
  _boardRevStr = (char *)_boardRevTable[int(_boardRev)];
};

bool
Config::aioC(){
  bool result;
  switch( Config::boardRev() ){
    case Config::AIO_C_1:     // I2C doesn't work on rev C, so we'll never see this
    case Config::UNKNOWN_PCBA: // Unknown means not E or beyond, so must be C
      result = true;
      break;
    default:
      result = false;
      break;
  }
  return result;
};
bool
Config::aioEorF(){
  bool result;
  switch( Config::boardRev() ){
    case Config::AIO_E_1:
    case Config::AIO_F_1:
      result = true;
      break;

    default:
      result = false;
      break;
  }
  return result;
};
bool
Config::aioGplus(){
  bool result;
  switch( Config::boardRev() ){
    case Config::AIO_G_1:
    case Config::AIO_I_2:
    case Config::AIO_I_5:
      result = true;
      break;

    default:
      result = false;
      break;
  }
  return result;
};


// Starting from our first possible series / sn, find the newest active entry,
// unless it is empty and we return the first one.
void
Config::_findActiveBlock(){

  _snBlock = _legacySnBlock;
  while( _snBlock > 0 ){
    bool isLocked = false;
    OtpFlash::lock(_snBlock - 1, isLocked );
    if( !isLocked ){
      break;
    }
    _snBlock--;
  }
}

uint32_t Config::getMfgDate()
{
  int32_t md {0};

  // if _nvStore succeeds, md will contain the manufacturing date, if not
  // md will be left at zero signifying a problem just as it is not set
  g_nvStore->read( NvStore::Int_ManufacturingDate, md );

  return md;
}

void Config::getMfgDateStr( char * str, int const size)
{
  uint32_t md = getMfgDate();

  snprintf( str, size, "%04lx-%02lx-%02lx", ((md >> 4*4) & 0xffff), ((md >> 2*4) & 0xff), (md & 0xff) );

}

bool
Config::setMfgDateStrOK( char * const mdStr )
{
  bool rc = false;  // assume failure
  //
  // convert ASCII string to 8 digit BCD packed in uint32_t
  //
  char * str = mdStr;

  int       nDigits {0};
  uint32_t  mdBcd   {0};

  int       month   {0};
  int       day     {0};

  while( nDigits < 8 && *str != '\0' )
  {
    char      ch = *str++;         // get the current character
    int       digit   {0};

    if( isdigit( ch ) )
    {
      digit = (ch - '0') & 0x7f;  // convert ASCII to BCD (ascii is only 7 bits)
      mdBcd <<= 4;                // make room for this digit
      mdBcd |= digit;             // add it
      nDigits++;                  // count it

      if( nDigits >= 5 && nDigits <= 6 )
      {
        month *= 10;
        month += digit;
      }
      if( nDigits >= 7 && nDigits <= 8 )
      {
        day *= 10;
        day += digit;
      }
    }
  };

  if( 8 == nDigits )
  {
    if( day >= 1 && day <= 31 && month >= 1 && month <= 12 )
    {
      // write it to NvStore and commit it
      g_nvStore->write( NvStore::Int_ManufacturingDate, mdBcd, true ); 
      rc = true;
    }
  }
  return rc;
}
