// Client.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include "CallbackHandler.h"

#include <iostream>
using namespace std;

/**
 * Functionality almost identical to the client() function in Network/main.cpp, but this is a standalone client application.
 */
int main(int argc, char *argv[])
{
    //cout << "Hello World!" << endl;; //TODO DJ: delete this line later.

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
      cerr << "need server name to connect to" << endl;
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

	//std::cout << "client started for server " << servername << " at port " << serverPort << " result " << res << std::endl; //TODO DJ: delete this line later.

    if (res)
    {
      char inputstr[100];

      do {
        memset(inputstr, 0, sizeof(inputstr));
        std::cin.getline(inputstr, sizeof(inputstr));

        //std::cout << "sending >>" << inputstr << std::endl; //TODO DJ: delete this line later.
        std::cout << "Client >> " << inputstr << std::endl; 

        // send command
        myComm.WriteToPartner(inputstr, strlen(inputstr) + 1);

        // wait some time - msecs
        OS_Sleep(100);

        // check for answers
        while (myComm.IsMessagePending())
          myComm.ProcessMessage();

      } while (strcmp(inputstr, "ENDE"));
    }
    myComm.Disconnect();

    return 0;
}



