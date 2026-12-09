#include "limiter.h"
#include "controller.h"

#pragma once

class AutoControl {
  public:
    enum AutoMode {
      AUTO,
      NO_DIVERTER,
      MANUAL_ROAST,
    };

    AutoControl( PID* roast );
    ~AutoControl() {};

    void mode(AutoMode val) {_mode = val;};
    AutoMode mode() {return _mode;};

    void enterReady();
    void enterRoast();
    void enterOther();

  private:
    AutoMode    _mode;
    PID     *_roast;
};


