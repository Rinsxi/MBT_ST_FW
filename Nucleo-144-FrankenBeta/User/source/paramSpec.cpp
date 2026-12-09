// ---------------------------------------------------------------------------
// paramSpec.cpp
//    
// Created: 8/28/2015
// ---------------------------------------------------------------------------

#include "paramSpec.h"

ParamSpec::ParamSpec(ParamType t) {
  this->safeInit(t);
}

ParamSpec::ParamSpec(ParamType t, int min, int max) {
  this->safeInit(t);
  if (t == INT) {
    _intMin = min;
    _intMax = max;
  }
}

ParamSpec::ParamSpec(ParamType t, float min, float max) {
  this->safeInit(t);
  if (t == FLOAT) {
    _floatMin = min;
    _floatMax = max;
  }
}

//
// private
//

void ParamSpec::safeInit(ParamType t) {
  _type = t;
  // use safe defaults that will cause range checking to fail
  _intMin   = 1;
  _intMax   = 0;
  _floatMin = 1;
  _floatMax = 0;
}
