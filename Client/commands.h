#ifndef COMMANDS_H_
#define COMMANDS_H_

#include <stdio.h>


typedef struct
{
	char cmd[10];
	char lamp[2];
	char brightness[4];
	char version[9];
	char user[21];
	char color[8];
	bool valid_params;
}ClientCmdParams_t;

/* Function prototypes */
ClientCmdParams_t* getClientCmds(void);
void evaluateCmds(const char* cmds);

#endif /* COMMANDS_H_ */
