// --------------------------------------------------------------------------
//  interlock.cpp
//
//  Description: Interlock reporting
//
//  Bill Fox, 21 January 2021
//
// --------------------------------------------------------------------------

#include "interlock.h"

Interlock::Interlock( bool const  enable)
  : _enable(enable)
{

}

Interlock::~Interlock()
{

}

bool Interlock::safe(size_t & linkStatus)
{
  bool safeStatus = true;

  /* link status is num of interlocks unless its updated in for loop*/
  linkStatus = static_cast<size_t>(InterlockList::NumInterlocks);

  if(_enable)
  {
    // scan from beginning (top) to end (bottom) for unasserted (off contactor)
    for(uint32_t link = 0; link < static_cast<int>(InterlockList::NumInterlocks) && (safeStatus); link++)
    {
      if (  ( not _linkMuted[link] ) /* link must not be muted */
            && isLinkBroken(link) ) /* link is broken */
      {
        if( EventID::InterlockBlower == _alarms[link] )
        //this is a proxy for determining if we're looking at the MainBlower interlock
        //better to check for a clear symbolic name of the interlock
        {
          // this logic is problematic because it relies on _blowerOnState to be current, but that only
          // happens when safe is called through AST, safe is called in highVoltage object without updating 
          // blowerOnState
          if ( _blowerOnState && _goToOn )
          {
            g_sysMon->event( MsgType::AST, EventID::InterlockBlower, SysMonResult::Fail, 0);
            // MainBlower Runtime will clear if the motor adequately recovers, we can use this to trigger clearing
            // InterlockBlower alarm. This is a hack. 
            g_sysMon->event( MsgType::AST, EventID::MainBlowerRuntime, SysMonResult::Fail, 0);
            _goToOn = false;
            //here we return that there is a problem with MainBlower Interlock, since the input is low
            //and we expect it to be on 
          }
        }

        /* set safeStatus false as soon as we see a broken link */
        safeStatus = false;

        /*
            we only return the first broken link since by default
            all other links will also report broken thereafter
        */
        linkStatus = (size_t)link;
      }
    }
  }
  else
  {
    /* if interlocks are not enabled just return safeStatus true and num of interlocks */
  }
  
  return safeStatus;
}

bool Interlock::isLinkBroken(uint32_t index)
{
  bool broken = false;

  if(index < static_cast<size_t>(InterlockList::NumInterlocks))
  {

    if(static_cast<size_t>(InterlockList::RelayCoilNegative) == index)
    {
      /* if index is relay coil - there is a hardware difference before board rev C1 */
      broken = ( Config::sr1MainBdC1plus() ?  not _chain[index].logic() : _chain[index].logic() );
    }
    else
    {
      /* for all other links, the logic is the same across board revisions */
      broken = not _chain[index].logic();
    }
    
  }
  return broken;
}


bool Interlock::isBroken()
{
  bool isTripped = false;

  for(size_t i = 0; (i < static_cast<size_t>(InterlockList::NumInterlocks)) && (!isTripped); i++)
  {
    if (  !_linkMuted[i] 
          && isLinkBroken(i) )
    {
      /* set to trippped if link is not currently muted */
      isTripped = true;
    }
  }

  return isTripped;
}

void Interlock::muteLink(InterlockList link)
{
  if(link < InterlockList::NumInterlocks)
  {
    /* mute the requested link */
    _linkMuted[static_cast<size_t>(link)] = true;
  }
}

void Interlock::unmuteLink(InterlockList link)
{
  if(link < InterlockList::NumInterlocks)
  {
    /* unmute the requested link */
    _linkMuted[static_cast<size_t>(link)] = false;
  }
}


const char * Interlock::logMsg()
{

  size_t index;
  this->safe(index);

  if(index == static_cast<size_t>(InterlockList::NumInterlocks))
  {
    return "SAFE ";
  }
  if(index < static_cast<size_t>(InterlockList::NumInterlocks) && (g_options->roaster() & Options::EnableInterlockFailDescription))
  {
    return _nameShortStrings[index];
  }

  return "FAIL?";
}

void Interlock::runAST( bool const blowerOnState )
{

  _blowerOnState = blowerOnState;

  size_t failIndex;
  this->safe(failIndex);


  //set the third argument (fail) to true when that is the index of the failure,
  // otherwise set it to false and reset the rest of the changeCounters
  for( uint32_t i = 0; i < static_cast<int>(InterlockList::NumInterlocks); i++)
  {
    g_sysMon->event( MsgType::AST, _alarms[i], failIndex == i, 0);
  }
}



//eof
