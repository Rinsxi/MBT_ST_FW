// --------------------------------------------------------------------------
//  quadDecoder.h
//
//  Description: Quadrature decoder, header
//
//  Bill Fox, 15 February 2021
//
// --------------------------------------------------------------------------
#pragma once
#include <cstddef>
#include <cstdint>
#include <atomic>

#include "stm32f4xx_hal.h"
#include "halHandles.h"
#include "opto.h"

class QuadDecoder {
  public:

    enum Name {
      Bypass,
      NumQuadDecoders,
    };

    QuadDecoder( Name const, TIM_HandleTypeDef * const, bool const onesComplement = false );
    ~QuadDecoder() {};

    // Getter(s)
    // Read the instantaneous value of the decoder counter
    uint16_t counter() const;

    // Setter(s)
    void counter(uint16_t const);

  private:

    Name              _name;
    TIM_HandleTypeDef *_handle;
    uint16_t          _invertMask  {0};

};
