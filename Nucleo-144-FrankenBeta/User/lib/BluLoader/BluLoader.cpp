#include "BluLoader.h"

uint32_t (*BluLoader::_millis)() = nullptr; 

bool BluLoader::parseVersionFromToken() {
  const char * str = _queue->string();
  // Search for the pattern "w%f:" within the string
  const char* start = strchr(str, '$');
  if (start) {
    // Check if ':' follows the pattern
    const char* end = strchr(start, ':');
    if (end) {
      // Temporary buffer to hold the token
      char token[Token::kMaxNumChars];
      size_t length = end - start + 1;
      
      // Check for buffer overflow
      if (length >= sizeof(token)) {
          return false;
      }

      // Copy the token into the buffer
      strncpy(token, start, length);
      token[length] = '\0'; // Null-terminate the token

      // Try to parse the float value
      // _weightStr = str;
      if (sscanf(token, "$%36[^:]:", versionStr) == 1) {
          _queue->clear();
          return true; // Successfully parsed the float value
      }     // _queue->clear();
    }
  }
  return false; // Format does not match or parsing failed
}
bool BluLoader::parseWeightFromToken() {
  const char * str = _queue->string();
  // Search for the pattern "w%f:" within the string
  const char* start = strchr(str, 'w');
  if (start) {
    // Check if ':' follows the pattern
    const char* end = strchr(start, ':');
    if (end) {
      // Temporary buffer to hold the token
      char token[Token::kMaxNumChars];
      size_t length = end - start + 1;
      
      // Check for buffer overflow
      if (length >= sizeof(token)) {
          return false;
      }

      // Copy the token into the buffer
      strncpy(token, start, length);
      token[length] = '\0'; // Null-terminate the token

      // Try to parse the float value
      // _weightStr = str;
      if (sscanf(token, "w%8[^:]:", weightStr) == 1) {
          _weight = atof(weightStr);
          _queue->clear();
          return true; // Successfully parsed the float value
      }     // _queue->clear();
      // if (sscanf(token, "w%d:", &_weight) >= 1) {
      //     _queue->clear();
      //     return true; // Successfully parsed the float value
      // }
    }
  }
  return false; // Format does not match or parsing failed
}

bool BluLoader::parseLoadResponseFromToken() {
  const char * str = _queue->string();
  // Search for the pattern "w%f:" within the string
  const char* successStr = "l1:";
  const char* successStr2 = "l2:";

  if (strstr(str, successStr) != NULL) {
    _queue->clear();
    return true;
  }
  else if (strstr(str, successStr2) != NULL) {
    _queue->clear();
    return true;
  }
  return false;
}

bool BluLoader::parseExitResponseFromToken() {
  const char * str = _queue->string();
  // Search for the pattern "w%f:" within the string
  const char* successStr = "x1:";

  if (strstr(str, successStr) != NULL) {
    _queue->clear();
    return true;
  }
  return false;
}

bool BluLoader::parseResponseFromToken(const char* successStr) {
  const char * str = _queue->string();
  // Search for the pattern "w%f:" within the string
  if (strstr(str, successStr) != NULL) {
    _queue->clear();
    return true;
  }
  return false;
}

const char * BluLoader::sendCommandAndGetResponseBlocking(Commands command, uint32_t timeoutDurationMillis){
  uint32_t timeoutTimer = HAL_GetTick();
  _queue->clear();
  _SerialPort->writeStr(bluCommandStr[command]);

  while(HAL_GetTick() - timeoutTimer < timeoutDurationMillis){
    //wait 
  }
  return _queue->string(); 
};
