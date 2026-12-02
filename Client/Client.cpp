// Client.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include "CallbackHandler.h"
#include "client_commands.h"

#include <cstring>
#include <iostream>
#include <string>
using namespace std;

static std::string buildCommand(const ClientCmdParams_t &params);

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

    std::shared_ptr<CommCallbacks> myCallbackHandler(new CallbackHandler());
    Communication myComm(myCallbackHandler);

    /**
    * Triggers setServerPort() and setActiveConnect() in TCPLayer,
    * then activates the connection via activate() in TCPLayer,
    * which calls TCPConnect() to establish the connection.
    */
    bool res = myComm.Connect(servername, serverPort);

    if (res)
    {
        char inputstr[100];

        do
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
            command += "\r\n";
            myComm.WriteToPartner(command.data(), (unsigned)command.length());

            // wait some time - msecs
            OS_Sleep(100);

            // check for answers
            while (myComm.IsMessagePending())
            {
                myComm.ProcessMessage();
            }
        } while (_stricmp(inputstr, "QUIT") != 0);
    }
    myComm.Disconnect();

    return 0;
}
