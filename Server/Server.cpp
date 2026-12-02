// Server.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <atomic>
#include <iostream>
#include <string>

#include "ServerCallbackHandler.h"
#include "server_commands.h"
#include "lamps.h"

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

static std::string defaultLampFilePath()
{
    char executablePath[MAX_PATH] = {};
    DWORD length = GetModuleFileNameA(nullptr, executablePath, MAX_PATH);
    std::string directory(executablePath, length);
    size_t separator = directory.find_last_of("\\/");
    if (separator != std::string::npos)
    {
        directory.resize(separator + 1);
    }
    std::string path = directory + "lampen.txt";
    if (GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES)
    {
        return path;
    }

    separator = directory.find_last_of("\\/", directory.length() - 2);
    if (separator != std::string::npos)
    {
        std::string parentDirectory = directory.substr(0, separator + 1);
        path = parentDirectory + "lampen.txt";
        if (GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES)
        {
            return path;
        }
        path = parentDirectory + "Server\\lampen.txt";
    }
    return path;
}

int main(int argc, char *argv[])
{
    unsigned short serverPort = 8000;

    std::shared_ptr<ServerCallbackHandler> serverCallbackHandler(new ServerCallbackHandler());
    std::shared_ptr<CommCallbacks> myCallbackHandler = serverCallbackHandler;
    Communication myComm(myCallbackHandler);

    serverCallbackHandler->SetCommunicationLayer(&myComm);

    const std::string lampFile = (argc > 1) ? argv[1] : defaultLampFilePath();
    int lampCount = lampsLoadFile(lampFile.c_str());
    if (lampCount == 0)
    {
        std::cerr << "No lamps loaded from " << lampFile << std::endl;
    }

    myComm.SetBusyMessage(std::string(REPLY_421_BUSY) + "\r\n");
    if (!myComm.Activate(serverPort))
    {
        std::cerr << "Could not start server on port " << serverPort << std::endl;
        return 1;
    }

    SetConsoleCtrlHandler(handleConsoleControl, TRUE);
    std::cout << "server started at port " << serverPort << std::endl;
    std::cout << "lamp list: " << lampFile << std::endl;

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

