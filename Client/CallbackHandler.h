#pragma once

#include <Communication.h>

class CallbackHandler : public CommCallbacks
{
public:
  // got connection from host / port
  virtual void NewConnectionCB(const char *hostname);

  virtual void ConnectionLost();

  virtual void DataReceived(const char *data, unsigned len);

  bool HasReceivedData() const { return m_dataReceived; }
  bool HasConnectionLost() const { return m_connectionLost; }
  void ResetReceivedData() { m_dataReceived = false; }

private:
  bool m_dataReceived = false;
  bool m_connectionLost = false;

};

