// Server.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <atomic>
#include <iostream>
#include <string>

#include "ServerCallbackHandler.h"
#include "server_commands.h"

static std::atomic_bool g_running(true);

static BOOL WINAPI handleConsoleControl(DWORD controlType)
{
    if (controlType == CTRL_C_EVENT || controlType == CTRL_BREAK_EVENT)
    {
        g_running = false;
        return TRUE;
    }
    return FALSE;
}

int main()
{
    unsigned short serverPort = 8000;

    std::shared_ptr<ServerCallbackHandler> serverCallbackHandler(new ServerCallbackHandler());
    std::shared_ptr<CommCallbacks> myCallbackHandler = serverCallbackHandler;
    Communication myComm(myCallbackHandler);

    serverCallbackHandler->SetCommunicationLayer(&myComm);

    myComm.SetBusyMessage(std::string(REPLY_421_BUSY) + "\r\n");
    if (!myComm.Activate(serverPort))
    {
        std::cerr << "Could not start server on port " << serverPort << std::endl;
        return 1;
    }

    SetConsoleCtrlHandler(handleConsoleControl, TRUE);
    std::cout << "server started at port " << serverPort << std::endl;
    while (g_running)
    {
        OS_Sleep(100);
        while (myComm.IsMessagePending())
        {
          myComm.ProcessMessage();
        }
        serverCallbackHandler->Tick();
    }

    serverCallbackHandler->Shutdown();
    while (myComm.IsConnected())
    {
        OS_Sleep(10);
        while (myComm.IsMessagePending())
        {
        myComm.ProcessMessage();
        }
    }
    myComm.Deactivate();
    SetConsoleCtrlHandler(handleConsoleControl, FALSE);
    return 0;
}

