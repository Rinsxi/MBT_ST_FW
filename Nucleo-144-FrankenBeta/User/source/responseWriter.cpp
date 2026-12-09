// ---------------------------------------------------------------------------
// responseWriter.cpp
//    
// Created: 9/7/2015
// ---------------------------------------------------------------------------

#include "responseWriter.h"
#include <string.h>
#include <stdio.h>    // for sprintf



ResponseWriter::ResponseWriter(SerialPortAsync* port)
  : _port(port),
    _kEolDelimiter('\r')
{
}

void ResponseWriter::sendResponse(Response response) {
  static char string[20];

  // error code (and invalid param num, if required)
  Cmd::Error errCode = response.errorCode();
  if (errCode == Cmd::INVALID_PARAM) {
    sprintf(string, "%d %d", errCode, response.invalidParamNum());
  } else {
    sprintf(string, "%d", errCode);
  }
  _port->writeStr(string);

  // values (for query commands)
  switch (response.valueType()) {
    case Response::STRING:
      _port->writeStr(" ");
      _port->writeStr(response.stringVal());
      break;
    case Response::INTS:
      for (int i = 0; i < response.numInts(); i++) {
        sprintf(string, " %d", response.intVal(i));
        _port->writeStr(string);
      }
      break;
    case Response::NONE:
    default:
      break;
  }
  snprintf(string, sizeof(string), " rx:%lx", response.getRxChecksum());
  _port->writeStr(string);
  _port->write(&_kEolDelimiter, 1);
}

void ResponseWriter::sendData(Response response) {
  static char string[20];

  // values - create an independent version
  int len = response.strLen();
  switch (response.valueType()) {
    case Response::STRING:
      if (len) {
        _port->write(response.stringVal(), len);
      }
      else {
        _port->writeStr(response.stringVal());
      }
      break;
    case Response::INTS:
      for (int i = 0; i < response.numInts(); i++) {
        sprintf(string, "%d ", response.intVal(i));
        _port->writeStr(string);
      }
      break;
    case Response::NONE:
    default:
      break;
  }
  if ((response.valueType() == Response::STRING) && (len != 0)) {
    // skip delimeter for a binary string
  }
  else {
    _port->write(&_kEolDelimiter, 1);
  }
}
