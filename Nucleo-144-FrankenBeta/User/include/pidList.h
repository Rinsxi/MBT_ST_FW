
#pragma once

#include "controller.h"
#include "limiter.h"

class PidList {

  public:


  PidList(Controller *controller);
  PidList(Limiter    *limiter);
  ~PidList() {};

  Controller* controller() {return _controller;};
  Limiter*    limiter() {return _limiter;};

  private:

  Controller* _controller;
  Limiter*    _limiter;
};
