// ---------------------------------------------------------------------------
// paramSpecs.cpp
//    
// Created: 8/28/2015
// ---------------------------------------------------------------------------

#include "paramSpecs.h"

ParamSpecs::ParamSpecs(int numSpecs, ParamSpec** specs,
                       bool isToolpath)
  : _kNumSpecs(numSpecs),
    _kSpecs(specs),
    _kIsToolpath(isToolpath)
{
}

