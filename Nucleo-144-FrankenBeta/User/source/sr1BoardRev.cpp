// --------------------------------------------------------------------------
//  boardRev.cpp
//
//  Description: Board revision ID read
//
//  Bill Fox, 24 April 2020
//
// --------------------------------------------------------------------------

#include "sr1BoardRev.h"


Sr1BoardRev::Sr1BoardRev
(
  GPIO const id0,
  GPIO const id1,
  GPIO const id2,
  GPIO const id3
  )
{
  _id[0]  = new Opto(id0);
  _id[1]  = new Opto(id1);
  _id[2]  = new Opto(id2);
  _id[3]  = new Opto(id3);

  _rev = 0;
  for(int i = 3; i >= 0; i--)
  {
    _rev |= int(_id[i]->logic()) << i;
  }
  _rev += Config::SR1_BD_FIRST;
};

int
Sr1BoardRev::rev( int &revision ){
  revision = _rev;
  return Subsystem::SS_OK;
}
