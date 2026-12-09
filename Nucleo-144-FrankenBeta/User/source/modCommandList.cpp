// ---------------------------------------------------------------------------
// mbCommandList.cpp
//    
// Created: 8/19/2019 Copenhagen
//
//

#include "modCommandList.h"

ModCommandList::ModCommandList() : _head(NULL) {}
ModCommandList::~ModCommandList() {}

bool ModCommandList::empty() { return (NULL == _head); }

    // This prepends a new value at the end of the list
void ModCommandList::push(ModCommand * adder) 
{
  ModCommand * n = _head;
  adder->_link = NULL;

  if ( empty() )
    _head = adder;
  else 
  {
    while (NULL != n->_link) // find the end
      n = n->_link;          
    n->_link = adder;
  }
}

ModCommand * ModCommandList::pop()
{
  ModCommand * n;
  
  n = _head;
  if (NULL != _head)
    _head = _head->_link;
  return n;
}

