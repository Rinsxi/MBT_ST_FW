// --------------------------------------------------------------------------
//  quadDecoder.cpp
//
//  Description: Quadrature decoder
//
//  Bill Fox, 15 February 2021
//
// --------------------------------------------------------------------------

#include "quadDecoder.h"

QuadDecoder::QuadDecoder(
    Name const name,
    TIM_HandleTypeDef * const handle,
    bool const onesComplement
    ) :
  _name(name),
  _handle(handle)
{
  _invertMask = onesComplement ? 0xffff : 0;
  HAL_TIM_Encoder_Start( _handle, TIM_CHANNEL_ALL );
};

uint16_t
QuadDecoder::counter() const{
  // Since this uses a macro, be certain to interpret as uint16_t
  // before converting to int
  return uint16_t(__HAL_TIM_GET_COUNTER( _handle ) ^ _invertMask);
}

void
QuadDecoder::counter(uint16_t const newCount){
  __HAL_TIM_SET_COUNTER( _handle, newCount ^ _invertMask);
};

//eof
