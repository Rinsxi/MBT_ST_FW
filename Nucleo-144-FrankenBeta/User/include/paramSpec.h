// ---------------------------------------------------------------------------
// paramSpec.h
//    
// Description: Contains requirements (type, range, etc.) for a command
//   parameter from remote host.
//
// Created: 8/28/2015
// ---------------------------------------------------------------------------

#pragma once

class ParamSpec {
public:
  enum ParamType {
    STRING,
    INT,
    FLOAT
  };

  ParamSpec(ParamType t);
  ParamSpec(ParamType t, int min, int max);
  ParamSpec(ParamType t, float min, float max);
  ~ParamSpec() {};

  // getters
  ParamType paramType() { return _type; }
  int intMin() { return _intMin; }
  int intMax() { return _intMax; }
  float floatMin() { return _floatMin; }
  float floatMax() { return _floatMax; }

private:
  ParamType _type;
  int       _intMin;
  int       _intMax;
  float     _floatMin;
  float     _floatMax;

  void safeInit(ParamType t);
};

