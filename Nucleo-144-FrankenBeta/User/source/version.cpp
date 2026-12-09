
// ---------------------------------------------------------------------------
// version.cpp
//    
// Created: 5/14/2018
// ---------------------------------------------------------------------------

#include <string.h>
#include "version.h"

// Redundant, but IAR can't track dependancy
#include "version.inc"  

#pragma message("Building version " VER_STR)
