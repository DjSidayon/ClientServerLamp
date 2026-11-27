#ifndef COMMANDS_H_
#define COMMANDS_H_

#include <stdio.h>

typedef enum 
{
	HELO = 0,
	LIST,
	SET,
	DIM,
	GET
	BLACKOUT,
	FADE,
	INFO,
	NOP,
	QUIT
}ClientCmd_t;

#endif /* COMMANDS_H_ */