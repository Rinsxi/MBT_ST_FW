
class SerialPortObserver {
public:
  SerialPortObserver() {};
  ~SerialPortObserver() {};
  virtual void charArrived_ISR(char c) = 0;  // pure virtual
};

