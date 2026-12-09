#ifndef LOGGER_H
#define LOGGER_H

#include "systemMonitor.h"
#include <functional>
#include <cstdio>

#define PRINT_LOG(fmt, ...) do { \
  g_sysMon->printf(MsgType::LOG, fmt , ##__VA_ARGS__); \
} while (0)

class BaseLogger {
public:
  virtual ~BaseLogger() = default;
  virtual uint32_t log(int length = entry_size/2) const = 0;
  virtual uint32_t printName() const = 0;
  size_t getNameLength(){ return name_length;};
  // virtual void logFixedLength(int length) const = 0;
  void setPositionIndex(int position){ position_index = position; };
  int getPositionIndex(){ return position_index; };

  BaseLogger(const char* name)
    : name_length(std::strlen(name)) {}

protected:
  static const int entry_size {1};
  size_t name_length;
  int position_index {0};
};

template <typename T>
class Logger : public BaseLogger {
public:
  Logger(const char* name, std::function<T()> func)
    : BaseLogger(name), name(name), func(func) {}

  uint32_t log(int length = entry_size/2) const override {
    T value = func();
    return printValue(value, length);
  }

  // void logFixedLength(int length) const override {
  //   T value = func();
  //   adjustAndPrint(value, length);
  // }
   
  uint32_t printName() const override {
    // PRINT_LOG("%s", name);
    return adjustAndPrint(name, entry_size);
  }

private:
  const char* name;
  std::function<T()> func;
  

  uint32_t printValue(int value, int length)  const {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%d", value);
    // PRINT_LOG("%s", buffer);
    return adjustAndPrint(buffer, length);
    // PRINT_LOG("Log [%s]: %d\n", name, value);
    // PRINT_LOG("%4d", value);
  }

  uint32_t printValue(float value, int length)  const {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%.2f", value);
    // PRINT_LOG("%s", buffer);
    return adjustAndPrint(buffer, length);
  }

  uint32_t printValue(const char* value, int length)  const {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%s", value);
    // adjustAndPrint(buffer);
    // strncpy(buffer, value, sizeof(buffer));
    // buffer[sizeof(buffer) - 1] = '\0'; 
    // PRINT_LOG("%s", buffer);
    return adjustAndPrint(buffer, length);

  }
  uint32_t printFullString(const char* value, int length) const {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%s", value);
    // adjustAndPrint(buffer);
    // strncpy(buffer, value, sizeof(buffer));
    // buffer[sizeof(buffer) - 1] = '\0'; 
    // PRINT_LOG("%s", buffer);
    return adjustAndPrint(buffer, length);

  }

  uint32_t printValue(char value, int length) const {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%c", value);
    // PRINT_LOG("%s", buffer);
    return adjustAndPrint(buffer, length);
  }

  uint32_t adjustAndPrint(const char* value, const uint32_t target_length) const {
    uint32_t value_length = std::strlen(value);
    // PRINT_LOG("%-*s", name_length/2, value);
    PRINT_LOG("%-*s", target_length, value);

    return value_length > target_length ? value_length : target_length;
  }
};

struct Node {
  BaseLogger* data;
  Node* next;

  Node(BaseLogger* data) : data(data), next(nullptr) {}
};

class LoggerList {
public:
  LoggerList() : head(nullptr) {}

  ~LoggerList() {
    Node* current = head;
    while (current != nullptr) {
      Node* next = current->next;
      delete current->data;
      delete current;
      current = next;
    }
  }

  void add(BaseLogger* logger) {
    Node* newNode = new Node(logger);
    if( head == nullptr ){
      head = newNode;
      tail = head;
    }
    else{
      tail->next = newNode;
      tail = newNode;
    }
  }
  void printDataJSON() const {
    // PRINT_LOG("%-15s", "");
    int curPosition = 0;
    Node* current = head;
    if( current != nullptr ){
      PRINT_LOG("{\"");
      current->data->printName();
      PRINT_LOG("\":\"");
      current->data->log(0);
      PRINT_LOG("\"");
      current = current->next;
    }
    while (current != nullptr) {
      PRINT_LOG(",\"");
      current->data->printName();
      PRINT_LOG("\":\"");
      current->data->log(0);
      PRINT_LOG("\"");
      curPosition++;
      current = current->next;
    }
    PRINT_LOG("}\r");
  }

  void printData() const {
    // PRINT_LOG("%-15s", "");
    int curPosition = 0;
    Node* current = head;
    if( current != nullptr ){
      // current->data->log(15 + 6);
      if( curPosition < current->data->getPositionIndex() ){
        PRINT_LOG("%-*s", current->data->getPositionIndex() - curPosition, "");
        curPosition = current->data->getPositionIndex();
      }
      curPosition += current->data->log(0);
      current = current->next;
    }
    while (current != nullptr) {
      if( curPosition < current->data->getPositionIndex() ){
        PRINT_LOG("%-*s", current->data->getPositionIndex() - curPosition, "");
        curPosition = current->data->getPositionIndex();//plus 1 for comma
      }
      PRINT_LOG(",");
      curPosition++;
      if (current->next == nullptr){
        current->data->log(32);
      }
      else{
        // current->data->log(current->data->getNameLength()/2);
        curPosition += current->data->log();
      }
      current = current->next;
    }
    PRINT_LOG("\r");
  }
  
  void printHeader() const {
    int curPosition = 0;
    Node* current = head;
    if( current != nullptr ){
      current->data->setPositionIndex(0);
      curPosition += current->data->printName();
      // curPosition += current->data->getNameLength();
      current = current->next;
    }
    while (current != nullptr) {
      PRINT_LOG(",");
      current->data->setPositionIndex(curPosition++);
      curPosition += current->data->printName();
      current = current->next;
      // current->data->setPositionIndex(curPosition++);
    }
    PRINT_LOG("\r");
  }

  void printEvenHeader() const {
    int curPosition = 0;
    int index = 0;
    int curKeyLength = 0;
    Node* current = head;
    if( current != nullptr ){
      // PRINT_LOG("   ");
      current->data->setPositionIndex(0);
      curPosition += current->data->printName() - 1;
      // current->data->printName();
    }
    index++;
    current = current->next;
    while (current != nullptr) {
      if( index % 2 == 0 ){
        PRINT_LOG(",");
        curPosition++;
        current->data->setPositionIndex(curPosition);
        curPosition += current->data->printName();
      }
      else {
        PRINT_LOG(",");
        curPosition++;
        // current->data->setPositionIndex(curPosition);
        curKeyLength = current->data->getNameLength();
        PRINT_LOG("%-*s", curKeyLength, "");
        curPosition += curKeyLength;
      }
      index++;
      current = current->next;
    }
    PRINT_LOG("\r");
  }

  void printOddHeader(char const * header_title) const {
    int curPosition = 0;
    int index = 0;
    int curKeyLength = 0;
    Node* current = head;
    // PRINT_LOG("%-*s,", current->data->getNameLength(), header_title);
    if( current != nullptr ){
      curKeyLength = current->data->getNameLength();
      PRINT_LOG("%-*s", curKeyLength, header_title);
      curPosition += curKeyLength - 1;
    }
    index++;
    current = current->next;
    while (current != nullptr) {
      if( index % 2 != 0 ){
        PRINT_LOG(",");
        curPosition++;
        current->data->setPositionIndex(curPosition);
        curPosition += current->data->printName();
      }
      else {
        curKeyLength = current->data->getNameLength();
        PRINT_LOG(",%-*s", curKeyLength, "");
        curPosition += curKeyLength;
        curPosition++;
      }
      index++;
      current = current->next;
    }
    PRINT_LOG("\r");
  }
private:
  Node* head;
  Node* tail;
};


#endif // LOGGER_H
