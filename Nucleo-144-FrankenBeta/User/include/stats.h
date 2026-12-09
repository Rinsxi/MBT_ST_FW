// ---------------------------------------------------------------------------
// stats.h
//
// Description: Stats for roast curve, or any other data we want to track
//
// Created: 2019-03-08
// Copyright 2019 Bellwether Coffee
// ---------------------------------------------------------------------------

#pragma once

class Stats {
  public:

    //Getters
    float mean();
    float rootMeanSquare();

    //Setters
    void reset();
    void sample(const float&);

    //Convenience functions
    //Variance percentage
    static constexpr float variancePercent(float reference, float measurement) {
      float result = 0.0;
      if(reference != 0.0) {
          result = (measurement - reference) * 100.0 / reference;
      }
      return result;
    }

    Stats();
    ~Stats() {};

  private:
    float sum, sumSquared;
    int   count;

};
