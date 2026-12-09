//
//  config.h Model configuration
//

#pragma once

#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>

#include "otpFlash.h"
#include "version.inc"


class Config {
  public:
    enum SERIES {
      UnknownSeries = 0,
      FirstSeries   = UnknownSeries,
      Pseries       = 1,
      Nseries       = 2,
      Mseries       = 3,
      Tseries       = 4,
      Qseries       = 5,
      TseriesProto  = 6,
      QseriesProto  = 7,
      TseriesNPI    = 8,
      Rseries       = 9,
      RseriesProto  = 10,
      RseriesNPI    = 11,
      Sseries       = 12,
      SseriesProto  = 13,
      SseriesNPI    = 14,
      Yseries       = 15,
      YseriesProto  = 16,
      YseriesNPI    = 17,
      UniversalSeries = 100,
      LastSeries      = UniversalSeries,
      numSeries,
    };

  //Use a macro since even a constexpr of constant parameters is not a constant.....
#define MODEL_FROM_SERIES_NUMBER(series, number) ( (((unsigned long)(series))<<24) | (unsigned long)(number) )
    //Supported build configurations
     enum MODEL {
      ModelUnknown      = MODEL_FROM_SERIES_NUMBER(UnknownSeries, 0),
      ModelUniversal    = MODEL_FROM_SERIES_NUMBER(UniversalSeries, 0),
      ModelRC_Px        = MODEL_FROM_SERIES_NUMBER(Pseries, 0),
      ModelRC_Nx        = MODEL_FROM_SERIES_NUMBER(Nseries, 0),
      ModelRC_Mx        = MODEL_FROM_SERIES_NUMBER(Mseries, 0),
      ModelRC_PTx       = MODEL_FROM_SERIES_NUMBER(TseriesProto,0),
      ModelRC_Tx        = MODEL_FROM_SERIES_NUMBER(Tseries, 0),
      ModelRC_PQx       = MODEL_FROM_SERIES_NUMBER(QseriesProto,0),
      ModelRC_Qx        = MODEL_FROM_SERIES_NUMBER(Qseries, 0),
      ModelRC_Rx        = MODEL_FROM_SERIES_NUMBER(Rseries, 0),
      ModelRC_PRx       = MODEL_FROM_SERIES_NUMBER(RseriesProto, 0),
      ModelRC_NRx       = MODEL_FROM_SERIES_NUMBER(RseriesNPI, 0),
      ModelRC_Sx        = MODEL_FROM_SERIES_NUMBER(Sseries, 0),
      ModelRC_PSx       = MODEL_FROM_SERIES_NUMBER(SseriesProto, 0),
      ModelRC_NSx       = MODEL_FROM_SERIES_NUMBER(SseriesNPI, 0),
      ModelRC_NTx       = MODEL_FROM_SERIES_NUMBER(TseriesNPI, 0),
      ModelRC_Yx        = MODEL_FROM_SERIES_NUMBER(Yseries, 0),
      ModelRC_PYx       = MODEL_FROM_SERIES_NUMBER(YseriesProto, 0),
      ModelRC_NYx       = MODEL_FROM_SERIES_NUMBER(YseriesNPI, 0),
    };

    enum SeriesID {
      P = ModelRC_Px,
      N = ModelRC_Nx,
      M = ModelRC_Mx,
      T = ModelRC_Tx,
      Q = ModelRC_Qx,
      R = ModelRC_Rx,
      S = ModelRC_Sx,
      Y = ModelRC_Yx,
      U = ModelUniversal,
      PT = ModelRC_PTx,
      PQ = ModelRC_PQx,
      PR = ModelRC_PRx,
      PS = ModelRC_PSx,
      PY = ModelRC_PYx,
      NT = ModelRC_NTx,
      NR = ModelRC_NRx,
      NS = ModelRC_NSx,
      NY = ModelRC_NYx,
      numSeriesIDs = numSeries,
    };

    // Notes for adding a new board revision, expecting only control boards now:
    //
    //  1. Add two lines for the new board revision, the first being CTL_X_Y where
    //  X is the board fab, and Y is the assembly revision and the second is the brief
    //  version CtlXY, with X and Y as above. Note original plan was to track board
    //  fab, but chnging rev for rework means we need to track assembly rev
    //  2. Add boolean function to identify the rev and also add it to CtlBdDPlus() to
    //  identify all rev D and beyond boards (B to D was a major redo, the rest are 
    //  minor updates, so far)
    //  3. Add board to _boardRevTable[] in config.cpp
    //  4. Update any switch statement using boardRev() to add the new board where
    //  appropriate (mostly in kiosk.cpp, but check globally)
    //  - For 4, include the use functions (e.g. sr1MainBd) AND the BOARD_REV (e.g.
    //  MAIN_BD_D).
    //
    enum BOARD_REV {
      AIO_C_1         = 0,
      AIO_CTL_FIRST   = AIO_C_1,
      AioC1           = AIO_C_1,
      AIO_E_1         = 1,
      AioE1           = AIO_E_1,
      AIO_F_1         = 2,
      AioF1           = AIO_F_1,
      AIO_G_1         = 3,
      AioG1           = AIO_G_1,
      AIO_I_2         = 4,
      AioI2           = AIO_I_2,
      CTL_B_1         = 5,
      CtlB1           = CTL_B_1,
      AIO_I_5         = 6,
      AioI5           = AIO_I_5,
      CTL_D_B         = 7,
      CtlDB           = CTL_D_B,
      CTL_D_E         = 8,
      CtlDE           = CTL_D_E,
      CTL_D_E1F2      = 9,
      CtlDE1F2        = CTL_D_E1F2,
      AIO_CTL_LAST_PLUS1,

      PYRA_EVT        = 11,
      PyraEvt         = PYRA_EVT,

      SR1_BD_FIRST    = 12,
      // The offset to SR1_BD_FIRST is the board ID read from the board
      // 0 - 7 are all Main Boards
      // 8 - 15 are Combo Boards
      MAIN_BD_A1      = 12,
      MAIN_BD_C1      = 13,
      MAIN_BD_D       = 14,
      MAIN_BD_E       = 15,
      MAIN_BD_E3      = 16,
      MAIN_BD_F       = 17,
      MAIN_BD_LAST    = MAIN_BD_F,          //Fix this for any new main board revisions
                                            //by editing the next two names. Only two more
                                            //revs allowed for main board...
      MAIN_BD_Future1 = 18,
      MAIN_BD_Future2 = 19,
      COMBO_BD_1      = 20,
      COMBO_BD_2      = 21,

      // new boards go in the white space above this line
      LastBoardPlus1,
      SR1_BD_LAST     = LastBoardPlus1 - 1,

      UNKNOWN_PCBA    = 50,
    };

    // Getters
    static inline constexpr SeriesID  seriesFromID( MODEL const id )  {return SeriesID((0x7f000000U & (unsigned long) id));};
    static inline constexpr SERIES    getSERIESfromId( MODEL const id )
    {
      return SERIES( seriesFromID( id ) >> 24 );
    }
    static inline constexpr unsigned long
                                      roasterNumberFromID( MODEL const id ) {return 0xffffff & (unsigned long) id;};
    static inline constexpr MODEL     id()                            {return _id;};
    static inline constexpr MODEL     model(SeriesID const s, unsigned long const n)
                                                                      {return MODEL(s | n);};
    static constexpr char *           modelStr()                      {return _nameStr;};
    static constexpr char *           serialNumber()                  {return _snStr;};

    void updateFromFlash(void){
      extractNameSnFromFlash( _series, _number, _id );
    }

    // A I/O board revisions determine many of the capabilities
    // Only way to distinguish v1.3 from 1.3.1 since all are Q series machines
    static bool aioC();
    static bool aioB()          { return aioC(); };
    static bool aioEorF();
    static bool aioGplus();
    static bool aioEplus()        { return aioEorF() || aioGplus(); };
    static bool aioI5()           { return boardRev() == AIO_I_5; };
    static bool ctlBdB()          { return boardRev() == CTL_B_1; };
    static bool ctlBdD()          { return boardRev() == CTL_D_B; }; // Second version of the control board
    static bool ctlBdE()          { return boardRev() == CTL_D_E; }; // Switch to using assembly rev for rev, sigh
    static bool ctlBdE1()         { return boardRev() == CTL_D_E1F2; }; // E1!!!!
    // Use ctlBdDplus() for all features added with rev D, so we just change this as new
    // revs come on line, hence only requiring changes where something varies from rev D
    static bool ctlBdDplus()      { return ctlBdD() || ctlBdE() || ctlBdE1(); };
    static bool ctlBoard()        { return ctlBdB() || ctlBdDplus(); }; // Any control board
    static bool v1p2()            { return aioB(); };
    static bool v1p3()            { return aioEorF(); };
    static bool v1p3p05()         { return not aioGplus() && 156 <= _number && _series == Qseries;};
    static bool v1p3p1()          { return aioGplus(); };
    static bool v2()              { return ctlBoard(); };

    // Deprecating sr1MainBd() with sr1Bd() to keep firmware functional for main board features that have
    // been kept the same on the Combo board. sr1Bd() is to be used in its place when the feature works
    // the same on both main and combo boards.
    static bool sr1MainBd()       { return (boardRev() >= SR1_BD_FIRST) && (boardRev() <= MAIN_BD_LAST); };
    static bool sr1MainBdA1()     { return MAIN_BD_A1 == boardRev(); };
    static bool sr1MainBdC1()     { return MAIN_BD_C1 == boardRev(); };
    static bool sr1MainBdC1plus() { return (boardRev() >= MAIN_BD_C1) && (boardRev() <= SR1_BD_LAST); };
    static bool sr1MainBdPreD()   { return (boardRev() >= SR1_BD_FIRST) && (boardRev() <  MAIN_BD_D);};
    static bool sr1MainBdDplus()  { return (boardRev() >= MAIN_BD_D) && (boardRev() <= SR1_BD_LAST); };
    static bool sr1MainBdEplus()  { return (boardRev() >= MAIN_BD_E) && (boardRev() <= SR1_BD_LAST); };
    static bool sr1MainBdE3plus() { return (boardRev() >= MAIN_BD_E3) && (boardRev() <= SR1_BD_LAST); };
    static bool sr1MainBdFplus()  { return (boardRev() >= MAIN_BD_F) && (boardRev() <= SR1_BD_LAST); };
    //
    // Going forward sr1ComboBd() is to be used for any feature available on all Combo boards and not main board
    static bool sr1ComboBd()      { return (boardRev() >= COMBO_BD_1) && (boardRev() <= SR1_BD_LAST); };

    // sr1Bd() eans any main or combo board
    static bool sr1Bd()           { return (boardRev() >= SR1_BD_FIRST) && (boardRev() <= SR1_BD_LAST); };


    static bool pyraHW()
    {
      return    Sseries == _series || SseriesProto == _series || SseriesNPI == _series
            ||  Yseries == _series || YseriesProto == _series || YseriesNPI == _series
            ;
    };
    static bool pyraSW()
    {
      return    Sseries == _configSeries || SseriesProto == _configSeries || SseriesNPI == _configSeries
            ||  Yseries == _configSeries || YseriesProto == _configSeries || YseriesNPI == _configSeries
            ;
    }
    static bool pyra() { return pyraHW() || pyraSW(); };


    static constexpr size_t otpBlocksEmpty(){
      bool isLocked = false;
      OtpFlash::lock(_snBlock, isLocked );
      if( !isLocked ){
        return _snBlock + 1;
      }else{
        return _snBlock;
      }
    }

    // Board Revision
    static void                 boardRev(int const r);
    static constexpr BOARD_REV  boardRev() { return _boardRev; };
    static constexpr char *     boardRevStr(){ return _boardRevStr; };

    // Setters
    bool writeFlash(SERIES const series, unsigned int const number)
      // We will return error if no block available
      { return _writeFlash( series, number, true );};

    // Constructor
    Config();
    ~Config(){};

    static constexpr char   *seriesStr(SERIES s){
      switch(s){
        case Pseries:
          return "P";
        case Nseries:
          return "N";
        case Mseries:
          return "M";
        case Tseries:
          return "T";
        case TseriesProto:
          return "PT";
        case Qseries:
          return "Q";
        case QseriesProto:
          return "PQ";
        case Rseries:
          return "R";
        case RseriesProto:
          return "PR";
        case Sseries:
          return "S";
        case SseriesProto:
          return "PS";
        case Yseries:
          return "Y";
        case YseriesProto:
          return "PY";
        case RseriesNPI:
          return "NR";
        case SseriesNPI:
          return "NS";
        case TseriesNPI:
          return "NT";
        case YseriesNPI:
          return "NY";
        case UniversalSeries:
          return "U";
        case UnknownSeries:
        default:
          return "?";
      };
    };

    // Manufacturing Date

    static uint32_t  getMfgDate();
    static void     getMfgDateStr( char *, int const );
    static bool     setMfgDateStrOK( char * const );

  private:
    bool _writeFlash(SERIES const series, unsigned int const number, bool const unconditional);
    void _findActiveBlock();
    void init();
    bool extractNameSnFromConfig(SERIES &, unsigned int &number, MODEL &id);
    bool extractNameSnFromFlash(SERIES &, unsigned int &number, MODEL &id);
    SERIES strToSeries(char const *const str);
    SERIES strToSeries(char const *const str, int &numChars);

    static SERIES       _series, _configSeries;
    static unsigned int _number;

    static const size_t _legacySnBlock {14};
    static size_t       _snBlock;

#if Debug || CD || QD || RD || SD || TD || UD || VD || XD || Beta || YD
  #define FW_DEBUG
#endif

  static char       _snStr[32];
  static char       _nameStr[32];
  static MODEL      _id;
  static const char _bwconfig[];

  static BOARD_REV  _boardRev;
  static char       *_boardRevStr;
  static const int  _boardRevBits   { 5 };
  static const int  _boardRevMask   { ((2 << (_boardRevBits - 1)) - 1) };

  //static char       *_boardRevTable[];  // Designated initializers must be C, not C++

  static constexpr MODEL _computeID(SERIES const s, unsigned long const n){return (MODEL)MODEL_FROM_SERIES_NUMBER( s, n );};

  static constexpr void _serialNumberStr(char *str, SERIES const series, unsigned int number) {
    sprintf(str, "%s%05u", seriesStr(series), number);
  };
  static constexpr void _commonNameStr(char *str, SERIES const series, unsigned int number){
    sprintf(str, "%s%1d", seriesStr(series), number);
  };

};
