#include "ServerCallbackHandler.h"
#include <iostream>

using namespace std;

ServerCallbackHandler::ServerCallbackHandler()
{
  myDll.Init();
}

ServerCallbackHandler::~ServerCallbackHandler()
{
  myDll.ShutDown();
}

/**
 * Called when a client has connected.
 * RFC: the server always speaks first and greets the client with 220.
 */
void ServerCallbackHandler::NewConnectionCB(const char *hostname)
{
  std::cout << "got new connection from " << hostname << std::endl;
  SendReply("220 DRCP/1.0 DMX server ready");
}

/**
 * Sends one reply to the client and adds the line end (CRLF).
 */
void ServerCallbackHandler::SendReply(const std::string &text)
{
  std::cout << "Server >> " << text << std::endl;

  if (myComm)
  {
    std::string line = text + "\r\n";
    myComm->WriteToPartner(line.c_str(), (unsigned)line.length());
  }
}

void ServerCallbackHandler::ConnectionLost()
{
  std::cout << "connection lost" << std::endl;
}

void ServerCallbackHandler::DataReceived(const char *data, unsigned len)
{
  // here we rely on the fact that the data is a string!
  std::cout << "got new data >>" << data << "<< len " << len << std::endl;

  // just send this back to the client
  if (myComm)
    myComm->WriteToPartner(data, len);
}
