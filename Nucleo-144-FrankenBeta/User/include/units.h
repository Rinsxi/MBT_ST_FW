// ---------------------------------------------------------------------------
// units.h
//
// Description: Global to handle units conversion
//
// Created: 12/8/2016
// ---------------------------------------------------------------------------

#pragma once

#include <string>
#include <cstring>
#include <cstdint>

class Units {
public:
  static constexpr float degFtoC(int degF) { return (float(degF) - 32.0) * 5.0 / 9.0; }
  static constexpr float degFtoC(float degF) { return (degF - 32.0) * 5.0 / 9.0; }
  static constexpr float degFtoC(double degF) { return (float(degF) - 32.0) * 5.0 / 9.0; }

  static constexpr float deltaFtoC(int degF) { return float(degF) * 5.0 / 9.0; }
  static constexpr float deltaFtoC(float degF) { return degF * 5.0 / 9.0; }
  static constexpr float deltaFtoC(double degF) { return float(degF) * 5.0 / 9.0; }

    // On arm-none-eabi, int32_t = long int (not int), so explicit long overloads are needed
    static constexpr float degFtoC(long degF) { return (float(degF) - 32.0) * 5.0 / 9.0; }
    static constexpr float deltaFtoC(long degF) { return float(degF) * 5.0 / 9.0; }

  static constexpr int degCtoF(float degC) { return int(degC * 9.0 / 5.0 + 32.0 + 0.5); }
  static constexpr float fDegCtoF(float degC) { return degC * 9.0 / 5.0 + 32.0 + .5; }

  static constexpr int deltaCtoF(float degC) { return int(degC * 9.0 / 5.0 + 0.5); }
  static constexpr float fDeltaCtoF(float degC) { return degC * 9.0 / 5.0 + 0.5; };

  static constexpr float min(float a, float b) { return (a < b) ? a : b;};
  static constexpr int min(int a, int b) { return (a < b) ? a : b;};
  static constexpr float max(float a, float b) { return (a > b) ? a : b;};
  static constexpr int max(int a, int b) { return (a > b) ? a : b;};

  static inline constexpr float bound( float const a, float const lowerBound, float const upperBound )
    { return min( upperBound, max( lowerBound, a )); };
  static inline constexpr int bound( int const a, int const lowerBound, int const upperBound )
    { return min( upperBound, max( lowerBound, a )); };

  static constexpr char *mColonS( char * str, int const secs) {
    snprintf( str, strlen(str)+1, "%2d:%02d", secs / 60, secs % 60 );
    return str;
  }

  static constexpr int16_t packArrayHL( uint8_t * const buf ) {return int16_t( (buf[0] << 8) | buf[1] ); };

  static constexpr bool within( float const var, float const targetLow, float const targetHigh ){
    return  var >= targetLow
            && var <= targetHigh;
  }

  static constexpr bool within( int const var, int const targetLow, int const targetHigh ){
    return  var >= targetLow
            && var <= targetHigh;
  }

private:
  // Disallow creating an instance of this object
  Units() {};
};
