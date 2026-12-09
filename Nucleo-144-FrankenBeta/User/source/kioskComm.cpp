// ---------------------------------------------------------------------------
// kioskComm.cpp
//    
// Created: 9/7/2016
// ---------------------------------------------------------------------------

/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include "kiosk.h"
#include "systemMonitor.h"

//#define DEBUG_TX
//#define DEBUG_RX

/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/

/* Public functions ----------------------------------------------------------*/

bool Kiosk::checkComms()
{
  bool ok = true;

  return (ok);
}

void Kiosk::commRxTask()
{
  Cmd cmd;
  Response response;

  // --- Main: comm Rx ---
  if (_hostCmdParser->commandTokensAvailable()) {
    TokenList cmdTokens = _hostCmdParser->commandTokens();
    static char tempRxPacketBuffer[100] = "";
    for (int i=0; i<cmdTokens.length(); i++)
    {
      Token* x = cmdTokens.next();
      strcat(tempRxPacketBuffer, x->string());
      if ( i != cmdTokens.length() - 1 ){
        strcat(tempRxPacketBuffer, " ");
      }
    }
    uint32_t checksum = response.crc32(tempRxPacketBuffer, strlen(tempRxPacketBuffer));
    response.setRxChecksum(checksum);

    cmd.clear();
    cmd.populate(cmdTokens);
    cmd.validate();
    this->executeCommand(cmd, response);
    if( Cmd::OK != cmd.errorCode() ){
      response.setStrVal(tempRxPacketBuffer);
      // response.setStrVal("", strlen(""));
      // for (int i=0; i<cmdTokens.length(); i++)
      // {
      //   Token* x = cmdTokens.next();
      //   response.addStrVal(x->string(), strlen(x->string()));
      // }
      g_sysMon->printf("bad api call CRC %u, string: %s \r", checksum, response.stringVal());
      this->sendResponse(&response);
    }
    _hostRespWriter->sendResponse(response);
    strcpy(tempRxPacketBuffer, "");
#ifdef DEBUG_RX
    for (int i=0; i<cmdTokens.length(); i++)
    {
      Token* x = cmdTokens.next();
      g_sysMon->printf("%s ", x->string());
    }
    g_sysMon->printf("\r");
#endif
#ifdef DEBUG_TX
    this->sendResponse(&response);
#endif
    _hostCmdParser->freeCommandTokens(cmdTokens);
  }

}

void Kiosk::sendResponse(Response* response) {

  // error code (and invalid param num, if required)
  Cmd::Error errCode = response->errorCode();
  if (errCode == Cmd::INVALID_PARAM) {
    g_sysMon->printf("%s: Invalid params, %d %d", __FUNCTION__, errCode, response->invalidParamNum());
  } else {
    g_sysMon->printf("%s: Invalid command structure, err=%d", __FUNCTION__, errCode);
  }

  // values (for query commands)
  switch (response->valueType()) {
    case Response::STRING:
      g_sysMon->printf(" %s", response->stringVal());
      break;
    case Response::INTS:
      for (int i = 0; i < response->numInts(); i++) {
        g_sysMon->printf(" %d", response->intVal(i));
      }
      break;
    case Response::NONE:
    default:
      break;
  }
  g_sysMon->printf("\r");
}
