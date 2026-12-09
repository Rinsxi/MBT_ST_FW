// --------------------------------------------------------------------------
//  sr1BoardRev.h
//
//  Description: main board revision ID read
//
//  Bill Fox, 2024
//
// --------------------------------------------------------------------------

#pragma once
#include <cstddef>
#include <cstdint>
#include "stmGpio.h"
#include "opto.h"
#include "subsystem.h"
#include "config.h"

class Sr1BoardRev {
  public:


    Sr1BoardRev(
        GPIO const id0,
        GPIO const id1,
        GPIO const id2,
        GPIO const id3
        );
    ~Sr1BoardRev(){};

    int     rev( int &revision);

  private:
    Opto  *_id[4]       {nullptr};

    int _rev            {0};
};

