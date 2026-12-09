// Client.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include "CallbackHandler.h"
#include "client_commands.h"

#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
using namespace std;

static std::string buildCommand(const ClientCmdParams_t &params);
static bool processUntilData(Communication &comm, CallbackHandler &callbackHandler,
                             std::chrono::seconds timeout);

static std::string buildCommand(const ClientCmdParams_t &params)
{
    std::string command = params.cmd;
    if (strcmp(params.cmd, "HELO") == 0)
    {
        command += " ";
        command += params.version;
        command += " ";
        command += params.user;
    }
    else if (strcmp(params.cmd, "SET") == 0)
    {
        command += " ";
        command += params.lamp;
        command += " ";
        command += params.color;
        if (params.brightness[0] != '\0')
        {
            command += " ";
            command += params.brightness;
        }
    }
    else if (strcmp(params.cmd, "DIM") == 0)
    {
        command += " ";
        command += params.lamp;
        command += " ";
        command += params.brightness;
    }
    else if (strcmp(params.cmd, "GET") == 0 && params.lamp[0] != '\0')
    {
        command += " ";
        command += params.lamp;
    }
    else if (strcmp(params.cmd, "FADE") == 0)
    {
        command += " ";
        command += params.lamp;
        command += " ";
        command += params.brightness;
        command += " ";
        command += params.time_ms;
    }
    return command;
}

static bool processUntilData(Communication &comm, CallbackHandler &callbackHandler,
                             std::chrono::seconds timeout)
{
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (!callbackHandler.HasReceivedData() && !callbackHandler.HasConnectionLost() &&
           std::chrono::steady_clock::now() < deadline)
    {
        while (comm.IsMessagePending())
        {
            comm.ProcessMessage();
        }
        if (!callbackHandler.HasReceivedData() && !callbackHandler.HasConnectionLost())
        {
            OS_Sleep(10);
        }
    }

    return callbackHandler.HasReceivedData();
}

// Functionality almost identical to the client() function in Network/main.cpp, but this is a standalone client application.
int main(int argc, char *argv[])
{
    unsigned short serverPort = 8000;
    const char *servername = nullptr;

    /**
    * Command line: Network.exe [server address] → argc: 2, argv[0] = Network.exe, argv[1] = server address
    * Otherwise: Network.exe → argc: 1, argv[0] = Network.exe, and the server is started.
    * Example: Client.exe 192.168.1.10
    */
    if (argc > 1)
    {
        servername = argv[1];
    }
    else
    {
        cerr << "Need server name to connect to\n" << endl;
        return -1;
    }

    std::shared_ptr<CallbackHandler> callbackHandler(new CallbackHandler());
    Communication myComm(callbackHandler);

    /**
    * Triggers setServerPort() and setActiveConnect() in TCPLayer,
    * then activates the connection via activate() in TCPLayer,
    * which calls TCPConnect() to establish the connection.
    */
    bool res = myComm.Connect(servername, serverPort);

    if (res)
    {
        if (!processUntilData(myComm, *callbackHandler, std::chrono::seconds(10)))
        {
            cerr << (callbackHandler->HasConnectionLost()
                         ? "Connection lost before the server greeting."
                         : "No response from server after connecting.")
                 << endl;
        }

        char inputstr[100];

        while (callbackHandler->HasReceivedData() && !callbackHandler->HasConnectionLost())
        {
            memset(inputstr, 0, sizeof(inputstr));
            std::cin.getline(inputstr, sizeof(inputstr));

            if (_stricmp(inputstr, "ENDE") == 0)
            {
                strcpy_s(inputstr, sizeof(inputstr), "QUIT");
            }

            evaluateCmds(inputstr);
            ClientCmdParams_t *params = getClientCmds();
            std::string command = params->valid_params ? buildCommand(*params) : inputstr;
            if (command.empty())
            {
                continue;
            }
            command += "\r\n";
            callbackHandler->ResetReceivedData();
            if (!myComm.WriteToPartner(command.data(), (unsigned)command.length()))
            {
                cerr << "Failed to queue command for transmission." << endl;
                break;
            }

            if (!processUntilData(myComm, *callbackHandler, std::chrono::seconds(10)))
            {
                cerr << (callbackHandler->HasConnectionLost()
                             ? "Connection lost before the server replied."
                             : "No response from server within 10 seconds.")
                     << endl;
                break;
            }

            while (myComm.IsMessagePending())
            {
                myComm.ProcessMessage();
            }

            if (_stricmp(inputstr, "QUIT") == 0)
            {
                break;
            }
        }
    }
    myComm.Disconnect();

    return 0;
}
