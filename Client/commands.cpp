#include "commands.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

bool evaluateCmds(const char* cmds)
{
	bool ret = false;
	const char* first_cmd = strtok((char*)cmds, " ");
	convertToUpper((char*)first_cmd, strlen(first_cmd));

	switch(*first_cmd)
	{
		case HELO:
			ret = evalHello(cmds);
			break;
		case LIST:
			ret = evalList(cmds);
			break;
		case SET:
			ret = evalSetLamp(cmds); //TODO DJ: farbname enum fehlt; helligkeit optional
			break;
		case DIM:
			ret = evalDimLamp(cmds);
			break;
		case GET:
			ret = evalGetLamp(cmds);
			break;
		case BLACKOUT:
			ret = true;
			break;
		case FADE:
			printf("INFO\n");
			break;
		case INFO:
			printf("NOP\n");
			break;
		case NOOP:
			printf("QUIT\n");
			break;
		case QUIT:
			printf("QUIT\n");
			break;
		default:
			break;
	}

	return ret;
}


static void convertToUpper(char* str, size_t len)
{
	for (size_t i = 0; i < len; i++)
	{
		str[i] = toupper(str[i]);
	}
}

static bool evalHello(const char* cmds)
{
	const char *first_cmd, *version, *user;

	if (sscanf(cmds, "%4s %8s %s", &first_cmd, &version, &user) == 3)
	{
		return true;
	}
	else
	{
		return false;
	}
}

static bool evalList(const char* cmds)
{
	const char* first_cmd;

	if (sscanf(cmds, "%4s", &first_cmd) == 1)
	{
		return true;
	}
	else
	{
		return false;
	}
}

static bool evalSetLamp(const char* cmds)
{
	const char* first_cmd;
	const unsigned short lamp;
	const char* color;
	const unsigned short brightness;
	
	if (sscanf(cmds, "%3s %1d %s %3d", &first_cmd, &lamp, &color, &brightness) == 4)
	{
		return true;
	}
	else
	{
		return false;
	}
}

static bool evalDimLamp(const char* cmds)
{
	const char* first_cmd;
	const unsigned short lamp;
	const unsigned short brightness;

	if (sscanf(cmds, "%3s %1d %3d", &first_cmd, &lamp, &brightness) == 3)
	{
		return true;
	}
	else
	{
		return false;
	}
}

static bool evalGetLamp(const char* cmds)
{
	const char* first_cmd;
	const unsigned short lamp;

	if (sscanf(cmds, "%3s %1d", &first_cmd, &lamp) == 2)
	{
		if ((lamp > 0) && (lamp <= 6))
		{
			return true;
		}
		else
		{
			return false;
		}
	}
	else if(strncmp(first_cmd, "GET", 3) == 0)
	{
		return true;
	}
	else
	{
		return false;
	}
}

static bool evalFadeLamp(const char* cmds)
{
	const char* first_cmd;
	const unsigned short lamp;
	const unsigned short brightness;
	const unsigned int time_ms;

	if (sscanf(cmds, "%4s %1d %3d %5d", &first_cmd, &lamp, &brightness, &time_ms) == 4)
	{
		return true;
	}
	else if ((lamp > 0) && (lamp <= 6))
	{
		return false;
	}
}