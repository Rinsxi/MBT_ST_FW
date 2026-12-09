#include "pidList.h"
#include "pid.h"

PidList::PidList(Controller *controller)
  :
    _controller(controller),
    _limiter(NULL)
{
};


PidList::PidList(Limiter *limiter)
  :
    _limiter(limiter),
    _controller(NULL)
{
};
