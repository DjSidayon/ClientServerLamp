#pragma once
#include <string>
#include <chrono>
#include <vector>
#include <Communication.h> //This is in the Network project, so it must be added as a reference to the Server project.

#include "DmxDllAccess.h"

class ServerCallbackHandler : public CommCallbacks
{
public:
    ServerCallbackHandler();
    virtual ~ServerCallbackHandler();

    void SetCommunicationLayer(Communication *comm)
    {
        myComm = comm;
    }

    // got connection from host / port
    virtual void NewConnectionCB(const char *hostname);

    virtual void ConnectionLost();

    virtual void DataReceived(const char *data, unsigned len);

    void Tick();
    void Shutdown();

private:
    void SendReply(const std::string &text);
    void SendReply(const std::vector<std::string> &lines);
    void CloseWithReply(const std::string &reply);

    Communication *myComm = nullptr;
    DmxDllAccess myDll;
    std::chrono::steady_clock::time_point m_lastActivity;
    bool m_connected = false;
    bool m_closePending = false;
};

