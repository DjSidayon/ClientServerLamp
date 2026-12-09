#include "CallbackHandler.h"
#include <iostream>

void CallbackHandler::NewConnectionCB(const char *hostname)
{
    std::cout << "Connection to '" << hostname << "' server established.\n" << std::endl;
}

void CallbackHandler::ConnectionLost()
{
    m_connectionLost = true;
    std::cout << "connection lost" << std::endl;
}

void CallbackHandler::DataReceived(const char *data, unsigned len)
{
    // here we rely on the fact that the data is a string!
    std::cout << "From Server >> " << data << std::endl;
    m_dataReceived = true;
}
