#ifndef CLIENT_COMMANDS_H_
#define CLIENT_COMMANDS_H_

#include <stdio.h>


typedef struct
{
    char cmd[10];
    char lamp[17];
    char brightness[5];
    char version[9];
    char user[33];
    char color[11];
    char time_ms[6];
    bool valid_params;
}ClientCmdParams_t;

/* Function prototypes */
ClientCmdParams_t* getClientCmds(void);
void evaluateCmds(const char* cmds);

#endif /* CLIENT_COMMANDS_H_ */
