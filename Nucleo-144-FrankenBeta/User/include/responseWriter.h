// ---------------------------------------------------------------------------
// response.h
//    
// Description: Stores command response data.
//
// Created: 9/7/2015
// ---------------------------------------------------------------------------

#pragma once

#include "response.h"
#include "serialPortAsync.h"

class ResponseWriter {
public:
  ResponseWriter(SerialPortAsync* port);
  ~ResponseWriter() {};

  void sendResponse(Response response);
  void sendData(Response response);

private:
  // constants
  const char _kEolDelimiter;
  
  // handles to other modules
  SerialPortAsync* _port;
};

