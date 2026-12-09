// ---------------------------------------------------------------------------
// paramSpecs.h
//    
// Description: A collection of ParamSpec pointers.
//
// Created: 8/28/2015
// ---------------------------------------------------------------------------

#pragma once

#include "paramSpec.h"

class ParamSpecs {
public:
  ParamSpecs(int numSpecs, 
             ParamSpec** specs, 
             bool isToolpath = false);
  ~ParamSpecs() {};

  ParamSpec** specs() { return _kSpecs; }
  int  numSpecs() { return _kNumSpecs; }
  bool isToolpath() { return _kIsToolpath; }

private:
  ParamSpec** _kSpecs;     // array of ParamSpec pointers
  const int   _kNumSpecs;  // size of array
  const bool  _kIsToolpath;
};

