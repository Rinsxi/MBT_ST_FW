// ---------------------------------------------------------------------------
// ModCommandList.h
//    
// Description: easy linked list for command queue
//
// Created: 8/16/2019 Copenhagen
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>
#include "modbusVFD.h"
#include "ModCommand.h"

class ModCommandList {
public:
  
    // constructor
    ModCommandList();
    ~ModCommandList();
    bool empty();
    void push(ModCommand *);
    ModCommand * pop();

private:
    ModCommand *_head; // this is the private member variable. It is just a pointer to the first Node
};

