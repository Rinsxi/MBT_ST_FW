// stats.cpp
// Description: Stats for roast curve tracking
//
// Created: 2019-03-08
// Copytright 2019 Bellwether Coffee
// -----------------------------------------------------------------------------

#include "stats.h"
#include <math.h>

Stats::Stats() :
  sum(0.0),
  sumSquared(0.0),
  count(0)
{
  reset();
};

void
Stats::reset(){
  sum = 0.0;
  sumSquared = 0.0;
  count = 0;
}

float
Stats::mean(){
  float result = -1.0;
  if(count){
    result = sum / float(count);
  }
  return result;
}

float
Stats::rootMeanSquare(){
  float result = -1.0;
  if((count > 0) && (sumSquared >= 0.0) ){
    result = sqrt( sumSquared / count );
  }
  return result;
}

void
Stats::sample(const float &sample){
  float newData = sample < 0.0 ? -sample : sample;
  sum += newData;

  sumSquared += sample * sample;

  count++;
}

