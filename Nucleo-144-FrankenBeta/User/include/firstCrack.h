// ---------------------------------------------------------------------------
// firstCrack.h
//
// Description: Class to detect first crack, header file
//
// Created: 2019-02-18
// Copyright 2019 Bellwether Coffee
// ---------------------------------------------------------------------------

#pragma once

class Limiter;  // Forward declaration

class FirstCrack {

  public:
    FirstCrack( Limiter *roastLimiter );
    ~FirstCrack() {};

    bool occurred() {return _occurred;};

    void  ISR();

  private:
    bool    _occurred;

    Limiter *_roastLimiter;
};
