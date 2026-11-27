#include "commands.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_TIME_MS		(60000)
#define MIN_BRIGHTNESS	(0)
#define MAX_BRIGHTNESS	(100)
#define INVALID			(-1)
#define LAMP_1			(1)
#define LAMP_6			(6)
#define ALL_LAMPS		(7)

/* Function prototypes */
static bool evalFadeLamp(const char* cmds);
static void convertToUpper(char* str, size_t len);
static bool evalHello(const char* cmds);
static bool evalSetLamp(const char* cmds);
static bool evalDimLamp(const char* cmds);
static bool evalGetLamp(const char* cmds);
static bool evalFadeLamp(const char* cmds);

/* Global variables */
static ClientCmdParams_t g_client_cmds;


void evaluateCmds(const char* cmds)
{
	bool ret = false;
	char* context = nullptr;

	const char* cmd = strtok_s((char*)cmds, " ", &context);

	if (cmd == nullptr)
	{
		return;
	}

	convertToUpper((char*)cmd, strlen(cmd));

	switch(*cmd)
	{
		case HELO:		ret = evalHello(cmds);		break;
		case LIST:		ret = true;					break;
		case SET:		ret = evalSetLamp(cmds);	break;
		case DIM:		ret = evalDimLamp(cmds);	break;
		case GET:		ret = evalGetLamp(cmds);	break;
		case BLACKOUT:	ret = true;					break;
		case FADE:		ret = evalFadeLamp(cmds);	break;
		case INFO:		ret = true;					break;
		case NOOP:		ret = true;					break;
		case QUIT:		ret = true;					break;
		default:		/* No action required. */	break;
	}
}


ClientCmdParams_t* getClientCmds()
{
	return &g_client_cmds;
}


/*************************************************** STATIC FUNCTIONS ***************************************************/
static void convertToUpper(char* str, size_t len)
{
	for (size_t i = 0; i < len; i++)
	{
		str[i] = toupper(str[i]);
	}
}

static bool evalHello(const char* cmds)
{
	char cmd[5];
	char version[9];
	char user[21] = {0};

	if (sscanf_s(cmds, "%4s %8s %20s", cmd, sizeof(cmd), version, sizeof(version), user, sizeof(user)) == 3)
	{
		if ((strncmp(version, "DRCP/1.0", 8) == 0) && (strlen(user) > 0))
		{
			return true;
		}
		else
		{
			return false;
		}
	}
	else
	{
		return false;
	}
}


static bool evalSetLamp(const char* cmds)
{
	bool found = false;
	char cmd[4];
	unsigned short lamp;
	char color[8] = {0};
	signed short brightness = INVALID;
	const char color_array[8][8] = {"ROT", "GRUEN", "BLAU", "WEISS", "GELB", "CYAN", "MAGENTA", "AUS"};

	convertToUpper((char*)color, strlen(color));
	
	if (sscanf_s(cmds, "%3s %1d %s %3d", cmd, sizeof(cmd), &lamp, color, sizeof(color), &brightness) == 4)
	{
		if ( ((lamp < LAMP_1) || (lamp > LAMP_6)) && 
			 ((brightness < MIN_BRIGHTNESS) || (brightness > MAX_BRIGHTNESS) || (brightness == INVALID)) )
		{
			for (int i = 0; i < 8; i++)
			{
				if (strncmp(color, color_array[i], strlen(color_array[i])) == 0)
				{
					found = true;
				}
			}

			if (!found)
			{
				return false;
			}

			return found;
		}
		else
		{
			return false;
		}
	}
	else
	{
		return true;
	}
}

static bool evalDimLamp(const char* cmds)
{
	char cmd[4];
	unsigned short lamp;
	signed short brightness = INVALID;

	if (sscanf_s(cmds, "%3s %1d %3d", cmd, sizeof(cmd), &lamp, &brightness) == 3)
	{
		if ( ((lamp < LAMP_1) || (lamp > LAMP_6)) && 
			 ((brightness < MIN_BRIGHTNESS) || (brightness > MAX_BRIGHTNESS) || (brightness == INVALID)) )
		{
			return false;
		}
		else
		{
			return true;
		}
	}
	else
	{
		return false;
	}
}

static bool evalGetLamp(const char* cmds)
{
	char cmd[4];
	unsigned short lamp = ALL_LAMPS;

	if (sscanf_s(cmds, "%3s %1d", cmd, sizeof(cmd), &lamp) == 2)
	{
		if ( (lamp < LAMP_1) || (lamp > LAMP_6) )
		{
			return false;
		}
		else
		{
			return true;
		}
	}
	else if( (strncmp(cmd, "GET", 3) == 0) && (lamp == ALL_LAMPS) )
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
	char cmd[5];
	unsigned short lamp;
	signed short brightness = INVALID;
	signed int time_ms = INVALID;

	if (sscanf_s(cmds, "%4s %1d %3d %5d", cmd, sizeof(cmd), &lamp, &brightness, &time_ms) == 4)
	{
		if ( ((lamp < LAMP_1) || (lamp > LAMP_6)) && 
			 ((brightness < MIN_BRIGHTNESS) || (brightness > MAX_BRIGHTNESS) || (brightness == INVALID)) && 
			 ((time_ms < MIN_BRIGHTNESS) || (time_ms > MAX_TIME_MS)) )
		{
			return false;
		}

		return true;
	}
	else
	{
		return false;
	}
}