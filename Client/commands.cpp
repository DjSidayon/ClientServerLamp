#include "commands.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_TIME_MS		("60000")
#define MIN_BRIGHTNESS	("0")
#define MAX_BRIGHTNESS	("100")
#define LAMP_1			("1")
#define LAMP_6			("6")
#define ALL_LAMPS		("7")

/* Function prototypes */
static bool evalFadeLamp(const char* cmds);
static void convertToUpper(char* str, size_t len);
static bool evalHello(const char* cmds);
static bool evalSetLamp(const char* cmds);
//static bool evalDimLamp(const char* cmds);
//static bool evalGetLamp(const char* cmds);
//static bool evalFadeLamp(const char* cmds);

/* Global variables */
static ClientCmdParams_t g_client_cmds;


void evaluateCmds(const char* cmds)
{
	bool ret = false;
	char* context = nullptr;

	(void)memset(&g_client_cmds, 0, sizeof(g_client_cmds));

	char temp[100];
	strcpy_s(temp, sizeof(temp), cmds);

	char* cmd = strtok_s(temp, " ", &context);

	printf("DBG: evaluateCmds() - cmd: %s\n", cmd);

	if (cmd == nullptr)
	{
		return;
	}

	convertToUpper(cmd, strlen(cmd));

	//TODO DJ: Will be deleted later. This is just for debugging purposes to see what command was sent.
	if (strncmp(cmd, "HELO", 4) == 0)			ret = evalHello(cmds);
	else if (strncmp(cmd, "LIST", 4) == 0)			ret = true;
	else if (strncmp(cmd, "SET", 3) == 0)			ret = evalSetLamp(cmds);
	else if (strncmp(cmd, "DIM", 3) == 0)			ret = true;//ret = evalDimLamp(cmds);
	else if (strncmp(cmd, "GET", 3) == 0)			ret = true;//ret = evalGetLamp(cmds);
	else if (strncmp(cmd, "BLACKOUT", 8) == 0)		ret = true;
	else if (strncmp(cmd, "FADE", 4) == 0)			ret = true;//ret = evalFadeLamp(cmds);
	else if (strncmp(cmd, "INFO", 4) == 0)			ret = true;
	else if (strncmp(cmd, "NOOP", 4) == 0)			ret = true;
	else if (strncmp(cmd, "QUIT", 4) == 0)			ret = true;
	else                                            ret = false;

	g_client_cmds.valid_params = ret;
}


ClientCmdParams_t* getClientCmds(void)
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
	char version[10];
	char user[21] = {0};

	if (sscanf_s(cmds, "%4s %9s %20s", cmd, sizeof(cmd), version, sizeof(version), user, sizeof(user)) == 3)
	{
		convertToUpper((char*)version, strlen(version));

		if ((strncmp(version, "DRCP/1.0", 8) == 0) && (strlen(user) > 0))
		{
			strncpy_s(g_client_cmds.cmd, sizeof(g_client_cmds.cmd), "HELO", strlen("HELO"));
			strncpy_s(g_client_cmds.version, sizeof(g_client_cmds.version), version, strlen(version));
			strncpy_s(g_client_cmds.user, sizeof(g_client_cmds.user), user, strlen(user));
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
	bool ret = true;
	bool found = false;
	char cmd[4];
	char lamp[2];
	char color[8];
	char brightness[4];
	const char color_array[8][8] = {"ROT", "GRUEN", "BLAU", "WEISS", "GELB", "CYAN", "MAGENTA", "AUS"};

	
	if (sscanf_s(cmds, "%3s %1d %s %3d", cmd, sizeof(cmd), lamp, sizeof(lamp), color, sizeof(color), brightness, sizeof(brightness)) == 4)
	{
		convertToUpper((char*)color, strlen(color));
		
		if ((strncmp(lamp, LAMP_1, 1) != 0) || (strncmp(lamp, LAMP_6, 1) != 0) &&
			((strncmp(brightness, MIN_BRIGHTNESS, strlen(MIN_BRIGHTNESS)) != 0) || (strncmp(brightness, MAX_BRIGHTNESS, strlen(MAX_BRIGHTNESS)) != 0)))
		{
			ret = false;
		}
		//if ( ((lamp < LAMP_1) || (lamp > LAMP_6)) && 
		//	 ((brightness < MIN_BRIGHTNESS) || (brightness > MAX_BRIGHTNESS) || (brightness == INVALID)) )
		//{
		//	ret = false;
		//}
		else
		{
			for (int i = 0; i < 8; i++)
			{
				if (strncmp(color, color_array[i], strlen(color_array[i])) == 0)
				{
					found = true;
					break;
				}
			}

			if (!found)
			{
				ret = false;
			}
		}
	}
	else
	{
		ret = false;
	}

	if (ret && found)
	{
		strncpy_s(g_client_cmds.cmd, sizeof(g_client_cmds.cmd), "SET", strlen("SET"));
		strncpy_s(g_client_cmds.lamp, sizeof(g_client_cmds.lamp), lamp, strlen(lamp));
		strncpy_s(g_client_cmds.brightness, sizeof(g_client_cmds.brightness), brightness, strlen(brightness));
		strncpy_s(g_client_cmds.color, sizeof(g_client_cmds.color), color, strlen(color));
	}

	return ret;
}

//static bool evalDimLamp(const char* cmds)
//{
//	char cmd[4];
//	unsigned short lamp;
//	signed short brightness = INVALID;
//
//	if (sscanf_s(cmds, "%3s %1d %3d", cmd, sizeof(cmd), &lamp, &brightness) == 3)
//	{
//		if ( ((lamp < LAMP_1) || (lamp > LAMP_6)) && 
//			 ((brightness < MIN_BRIGHTNESS) || (brightness > MAX_BRIGHTNESS) || (brightness == INVALID)) )
//		{
//			return false;
//		}
//		else
//		{
//			return true;
//		}
//	}
//	else
//	{
//		return false;
//	}
//}
//
//static bool evalGetLamp(const char* cmds)
//{
//	char cmd[4];
//	unsigned short lamp = ALL_LAMPS;
//
//	if (sscanf_s(cmds, "%3s %1d", cmd, sizeof(cmd), &lamp) == 2)
//	{
//		if ( (lamp < LAMP_1) || (lamp > LAMP_6) )
//		{
//			return false;
//		}
//		else
//		{
//			return true;
//		}
//	}
//	else if( (strncmp(cmd, "GET", 3) == 0) && (lamp == ALL_LAMPS) )
//	{
//		return true;
//	}
//	else
//	{
//		return false;
//	}
//}
//
//static bool evalFadeLamp(const char* cmds)
//{
//	char cmd[5];
//	unsigned short lamp;
//	signed short brightness = INVALID;
//	signed int time_ms = INVALID;
//
//	if (sscanf_s(cmds, "%4s %1d %3d %5d", cmd, sizeof(cmd), &lamp, &brightness, &time_ms) == 4)
//	{
//		if ( ((lamp < LAMP_1) || (lamp > LAMP_6)) && 
//			 ((brightness < MIN_BRIGHTNESS) || (brightness > MAX_BRIGHTNESS) || (brightness == INVALID)) && 
//			 ((time_ms < MIN_BRIGHTNESS) || (time_ms > MAX_TIME_MS)) )
//		{
//			return false;
//		}
//
//		return true;
//	}
//	else
//	{
//		return false;
//	}
//}