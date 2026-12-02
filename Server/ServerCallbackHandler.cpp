#include "ServerCallbackHandler.h"
#include "server_commands.h"
#include "lamps.h"

#include <iostream>

ServerCallbackHandler::ServerCallbackHandler()
{
    myDll.Init();
    lampsInit(&myDll);
}

ServerCallbackHandler::~ServerCallbackHandler()
{
    myDll.ShutDown();
}

void ServerCallbackHandler::NewConnectionCB(const char *hostname)
{
    std::cout << "Connection to '" << hostname << "' client established." << std::endl;
    serverCmdsNewSession();
    m_connected = true;
    m_closePending = false;
    m_lastActivity = std::chrono::steady_clock::now();
    SendReply(REPLY_220_READY);
}

void ServerCallbackHandler::SendReply(const std::string &text)
{
    std::cout << "Server >> " << text << std::endl;

    if (myComm)
    {
        std::string line = text + "\r\n";
        myComm->WriteToPartner(line.data(), (unsigned)line.length());
    }
}

void ServerCallbackHandler::SendReply(const std::vector<std::string> &lines)
{
    if (!myComm || lines.empty())
    {
        return;
    }

    std::string response;
    for (const std::string &line : lines)
    {
        std::cout << "Server >> " << line << std::endl;
        response += line;
        response += "\r\n";
    }
    myComm->WriteToPartner(response.data(), (unsigned)response.length());
}

void ServerCallbackHandler::CloseWithReply(const std::string &reply)
{
    if (!myComm || !m_connected || m_closePending)
    {
        return;
    }

    std::string response = reply + "\r\n";
    std::cout << "Server >> " << reply << std::endl;
    m_closePending = true;
    myComm->CloseConnection(response.data(), (unsigned)response.length());
}

void ServerCallbackHandler::ConnectionLost()
{
    std::cout << "connection lost" << std::endl;
    m_connected = false;
    m_closePending = false;
    serverCmdsNewSession();
}

void ServerCallbackHandler::DataReceived(const char *data, unsigned len)
{
    if (!m_connected || m_closePending)
    {
        return;
    }

    m_lastActivity = std::chrono::steady_clock::now();
    ServerReply_t reply = serverCmdsFeed(data, len);
    if (reply.close_connection)
    {
        std::string response;
        for (const std::string &line : reply.lines)
        {
            std::cout << "Server >> " << line << std::endl;
            response += line;
            response += "\r\n";
        }
        m_closePending = true;
        myComm->CloseConnection(response.data(), (unsigned)response.length());
    }
    else
    {
        SendReply(reply.lines);
    }
}

void ServerCallbackHandler::Tick()
{
    lampsTick();
    if (m_connected && !m_closePending &&
        std::chrono::steady_clock::now() - m_lastActivity >= std::chrono::seconds(DRCP_IDLE_TIMEOUT_S))
    {
        CloseWithReply(REPLY_421_TIMEOUT);
    }
}

void ServerCallbackHandler::Shutdown()
{
    CloseWithReply(REPLY_421_SHUTDOWN);
}
