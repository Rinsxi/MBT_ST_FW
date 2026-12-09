// ---------------------------------------------------------------------------
// ModValue.h
//    
// Description: Value holder for multiple values on the modbus.
//
// Created: 10/03/2019 Copenhagen
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>

class ModValue {
public:
  enum rType {
    MV_EMPTY,
    MV_F32T,
    MV_U16T
  };

       ModValue(void)         { _holdType = MV_EMPTY; };
       ModValue(float fval)   { _holdType = MV_F32T; _val.f = fval; };
       ModValue(int val)      { _holdType = MV_U16T; _val.u16 = (uint16_t) val; };
       ModValue(uint16_t val) { _holdType = MV_U16T; _val.u16 = val; };
       ~ModValue() {};

//  void     setType( rType set )  { _holdType = set; };  //careful, val undefined now.
  rType    getType()             { return(_holdType); };
  float    getFloat()            { return(_val.f);    };
  uint16_t getUInt16()           { return(_val.u16);  };
  bool     equals(ModValue x)    { switch(_holdType) {
                                       default:
                                       case MV_EMPTY: return (x.getType() == MV_EMPTY);
                                       case MV_F32T:  return (x.getFloat() == _val.f);
                                       case MV_U16T:  return (x.getUInt16() == _val.u16);
                                 } };
  char *   str(char *s, int n)   { switch(_holdType) {
                                       default:
                                       case MV_EMPTY:snprintf(s,n,"<n.a.>"); break;
                                       case MV_F32T: snprintf(s,n,"%5.2f",_val.f ); break;
                                       case MV_U16T: snprintf(s,n,"%04x",_val.u16 ); break;
                                   } return s; };

  rType _holdType;
  union {
    float    f;
    uint8_t  b4[4];
    uint16_t u16;
  } _val;
private:

};

