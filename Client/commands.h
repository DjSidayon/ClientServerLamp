#ifndef COMMANDS_H_
#define COMMANDS_H_

#include <stdio.h>

typedef enum 
{
	HELO = 0,
	LIST,
	SET,
	DIM,
	GET,
	BLACKOUT,
	FADE,
	INFO,
	NOOP,
	QUIT
}ClientCmd_t;

typedef struct
{
	ClientCmd_t cmd;
	unsigned short lamp;
	signed short brightness;
}ClientCmdParams_t;

#endif /* COMMANDS_H_ */