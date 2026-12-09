#include "server_commands.h"
#include "lamps.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define MIN_TIME_MS       (0)
#define MAX_TIME_MS       (60000)
#define MIN_BRIGHTNESS    (0)
#define MAX_BRIGHTNESS    (100)
#define MAX_ARGS          (8)      /* mehr braucht kein Befehl, Rest -> 501 */

typedef std::vector<std::string> Args_t;
typedef void (*CmdHandler_t)(const Args_t& args, ServerReply_t* reply);

typedef struct
{
	const char*  name;
	CmdHandler_t handler;
	bool         allowed_before_helo;   /* RFC: vor HELO nur HELO, NOOP, QUIT */
} CmdEntry_t;

typedef struct
{
	const char* name;
	uint32_t    rgbw;
} ColorEntry_t;

/* Function prototypes */
static void cmdHelo(const Args_t& args, ServerReply_t* reply);
static void cmdList(const Args_t& args, ServerReply_t* reply);
static void cmdSet(const Args_t& args, ServerReply_t* reply);
static void cmdDim(const Args_t& args, ServerReply_t* reply);
static void cmdGet(const Args_t& args, ServerReply_t* reply);
static void cmdBlackout(const Args_t& args, ServerReply_t* reply);
static void cmdFade(const Args_t& args, ServerReply_t* reply);
static void cmdInfo(const Args_t& args, ServerReply_t* reply);
static void cmdNoop(const Args_t& args, ServerReply_t* reply);
static void cmdQuit(const Args_t& args, ServerReply_t* reply);

static void        addLine(ServerReply_t* reply, const std::string& line);
static void        addChangeResult(ServerReply_t* reply, bool sent_to_dmx, const char* ok_text);
static size_t      splitArgs(const char* line, std::string* cmd, Args_t* args);
static void        convertToUpper(std::string* str);
static bool        parseDecimal(const std::string& str, size_t max_digits, long* value);
static bool        parseBrightness(const std::string& str, int* brightness);
static const char* parseColor(const std::string& str, uint32_t* rgbw);
static bool        isValidLampSyntax(const std::string& str);
static Lamp_t*     findLamp(const std::string& str);
static bool        isValidClientName(const std::string& str);

/* Global variables */
static const CmdEntry_t g_cmd_table[] =
{
	{ "HELO",     cmdHelo,     true  },
	{ "LIST",     cmdList,     false },
	{ "SET",      cmdSet,      false },
	{ "DIM",      cmdDim,      false },
	{ "GET",      cmdGet,      false },
	{ "BLACKOUT", cmdBlackout, false },
	{ "FADE",     cmdFade,     false },
	{ "INFO",     cmdInfo,     false },
	{ "NOOP",     cmdNoop,     true  },
	{ "QUIT",     cmdQuit,     true  },
};

static const ColorEntry_t g_color_table[] =
{
	{ "ROT",     0xFF000000u },
	{ "GRUEN",   0x00FF0000u },
	{ "BLAU",    0x0000FF00u },
	{ "WEISS",   0x000000FFu },
	{ "GELB",    0xFFFF0000u },
	{ "CYAN",    0x00FFFF00u },
	{ "MAGENTA", 0xFF00FF00u },
	{ "AUS",     0x00000000u },
};

static SessionState_t g_state = SESSION_WAIT_FOR_HELO;
static std::string    g_client_name;
static std::string    g_line_buffer;
static bool           g_discard_line = false;


void serverCmdsNewSession(void)
{
	g_state = SESSION_WAIT_FOR_HELO;
	g_client_name.clear();
	g_line_buffer.clear();
	g_discard_line = false;
}


/*
 * TCP ist ein Bytestrom: Daten sammeln und erst bei Zeilenende (LF) auswerten.
 * CR wird ignoriert, damit CRLF und nur LF funktionieren.
 */
ServerReply_t serverCmdsFeed(const char* data, unsigned len)
{
	ServerReply_t result;
	result.close_connection = false;

	for (unsigned i = 0; i < len; i++)
	{
		char c = data[i];

		if (c == '\r')
		{
			continue;
		}

		if (c == '\n')
		{
			ServerReply_t one;
			one.close_connection = false;

			if (g_discard_line)
			{
				/* RFC: alles bis zum Zeilenende verwerfen, dann 500 */
				printf("Client << (Zeile laenger als %d Zeichen)\n", DRCP_MAX_LINE_LEN);
				addLine(&one, "500 Line too long");
				g_discard_line = false;
			}
			else if (!g_line_buffer.empty())
			{
				one = evaluateServerCmd(g_line_buffer.c_str());
			}
			g_line_buffer.clear();

			result.lines.insert(result.lines.end(), one.lines.begin(), one.lines.end());
			if (one.close_connection)
			{
				result.close_connection = true;
				break;   /* nach 221 nichts mehr auswerten */
			}
			continue;
		}

		if (g_discard_line)
		{
			continue;
		}

		g_line_buffer += c;
		if (g_line_buffer.size() > (size_t)(DRCP_MAX_LINE_LEN - 2))   /* -2 fuer CRLF */
		{
			g_discard_line = true;
			g_line_buffer.clear();
		}
	}

	return result;
}


ServerReply_t evaluateServerCmd(const char* line)
{
	ServerReply_t reply;
	reply.close_connection = false;

	std::string cmd;
	Args_t      args;

	printf("\nFrom Client >> %s\n", line);

	size_t argc = splitArgs(line, &cmd, &args);
	if (cmd.empty())
	{
		return reply;   /* nur Leerzeichen -> ignorieren */
	}

	convertToUpper(&cmd);

	const CmdEntry_t* entry = nullptr;
	for (size_t i = 0; i < sizeof(g_cmd_table) / sizeof(g_cmd_table[0]); i++)
	{
		if (cmd == g_cmd_table[i].name)
		{
			entry = &g_cmd_table[i];
			break;
		}
	}

	/* RFC: ein unbekannter Befehl bekommt immer 500 */
	if (entry == nullptr)
	{
		addLine(&reply, "500 Unknown command");
		return reply;
	}

	/* RFC: Sequence of Commands and Replies */
	if ((g_state == SESSION_WAIT_FOR_HELO) && !entry->allowed_before_helo)
	{
		addLine(&reply, "503 Bad sequence, send HELO DRCP/<version> <name>");
		return reply;
	}
	if ((g_state == SESSION_READY) && (cmd == "HELO"))
	{
		addLine(&reply, "503 Bad sequence, already logged in");
		return reply;
	}

	if (argc > MAX_ARGS)
	{
		addLine(&reply, "501 Bad parameter, too many parameters");
		return reply;
	}

	entry->handler(args, &reply);
	return reply;
}


SessionState_t serverCmdsGetState(void)
{
	return g_state;
}


const char* serverCmdsGetClientName(void)
{
	return g_client_name.c_str();
}


/*************************************************** COMMAND HANDLERS ***************************************************/

/* HELO DRCP/1.0 <name> */
static void cmdHelo(const Args_t& args, ServerReply_t* reply)
{
	if (args.size() != 2)
	{
		addLine(reply, "501 Bad parameter, use HELO " DRCP_VERSION " <name>");
		return;
	}

	std::string version = args[0];
	convertToUpper(&version);

	if (version != DRCP_VERSION)
	{
		if (version.compare(0, 5, "DRCP/") == 0)
		{
			addLine(reply, "505 Version not supported, use " DRCP_VERSION);
		}
		else
		{
			addLine(reply, "501 Bad parameter, use HELO " DRCP_VERSION " <name>");
		}
		return;
	}

	if (!isValidClientName(args[1]))
	{
		addLine(reply, "501 Bad parameter, name must be 1-32 chars A-Z a-z 0-9 - _");
		return;
	}

	g_client_name = args[1];
	g_state       = SESSION_READY;
	addLine(reply, "200 Hello " + g_client_name);
}


/* LIST */
static void cmdList(const Args_t& args, ServerReply_t* reply)
{
	if (!args.empty())
	{
		addLine(reply, "501 Bad parameter, LIST has no parameters");
		return;
	}

	addLine(reply, "\r\n211-Lamps " + std::to_string(lampsCount()));
	for (int n = LAMP_MIN; n <= LAMP_MAX; n++)
	{
		const Lamp_t* lamp = lampsGetByNumber(n);
		if (lamp != nullptr)
		{
			addLine(reply, "211-" + std::to_string(lamp->number) + " " + lamp->name);
		}
	}
	addLine(reply, "211 End");
}


/* SET <lampe> <farbe> [<helligkeit>] */
static void cmdSet(const Args_t& args, ServerReply_t* reply)
{
	uint32_t rgbw       = 0;
	int      brightness = MAX_BRIGHTNESS;   /* ohne <helligkeit> gilt 100 % */

	if ((args.size() < 2) || (args.size() > 3))
	{
		addLine(reply, "501 Bad parameter, use SET <lamp> <color> [<brightness>]");
		return;
	}
	if (!isValidLampSyntax(args[0]))
	{
		addLine(reply, "501 Bad parameter, lamp must be 1-6 or a lamp name");
		return;
	}

	const char* color_error = parseColor(args[1], &rgbw);
	if (color_error != nullptr)
	{
		addLine(reply, color_error);
		return;
	}

	if ((args.size() == 3) && !parseBrightness(args[2], &brightness))
	{
		addLine(reply, "501 Bad parameter, brightness must be 0-100");
		return;
	}

	Lamp_t* lamp = findLamp(args[0]);
	if (lamp == nullptr)
	{
		addLine(reply, "550 No such lamp");
		return;
	}

	addChangeResult(reply, lampsSet(lamp, rgbw, brightness), "200 OK");
}


/* DIM <lampe> <helligkeit> */
static void cmdDim(const Args_t& args, ServerReply_t* reply)
{
	int brightness = 0;

	if (args.size() != 2)
	{
		addLine(reply, "501 Bad parameter, use DIM <lamp> <brightness>");
		return;
	}
	if (!isValidLampSyntax(args[0]))
	{
		addLine(reply, "501 Bad parameter, lamp must be 1-6 or a lamp name");
		return;
	}
	if (!parseBrightness(args[1], &brightness))
	{
		addLine(reply, "501 Bad parameter, brightness must be 0-100");
		return;
	}

	Lamp_t* lamp = findLamp(args[0]);
	if (lamp == nullptr)
	{
		addLine(reply, "550 No such lamp");
		return;
	}

	addChangeResult(reply, lampsDim(lamp, brightness), "200 OK");
}


/* GET [<lampe>] */
static void cmdGet(const Args_t& args, ServerReply_t* reply)
{
	char line[160];

	if (args.size() > 1)
	{
		addLine(reply, "501 Bad parameter, use GET [<lamp>]");
		return;
	}

	Lamp_t* only = nullptr;
	if (args.size() == 1)
	{
		if (!isValidLampSyntax(args[0]))
		{
			addLine(reply, "501 Bad parameter, lamp must be 1-6 or a lamp name");
			return;
		}
		only = findLamp(args[0]);
		if (only == nullptr)
		{
			addLine(reply, "550 No such lamp");
			return;
		}
	}

	lampsTick();   /* RFC: GET liefert waehrend eines Fades die aktuelle Helligkeit */
	/* Put the GET payload below the client's generic "From Server >>" prefix. */
	bool first_output_line = true;

	for (int n = LAMP_MIN; n <= LAMP_MAX; n++)
	{
		const Lamp_t* lamp = lampsGetByNumber(n);
		if ((lamp == nullptr) || ((only != nullptr) && (lamp != only)))
		{
			continue;
		}

		const unsigned int rgbw = (unsigned int)lamp->rgbw;
		const unsigned int brightness = (unsigned int)lamp->brightness;
		const unsigned int red = (((rgbw >> 24) & 0xFFu) * brightness) / 100u;
		const unsigned int green = (((rgbw >> 16) & 0xFFu) * brightness) / 100u;
		const unsigned int blue = (((rgbw >> 8) & 0xFFu) * brightness) / 100u;
		const unsigned int white = ((rgbw & 0xFFu) * brightness) / 100u;
		const char* color_name = brightness == 0 ? "AUS" : nullptr;
		for (size_t i = 0; brightness > 0 && i < sizeof(g_color_table) / sizeof(g_color_table[0]); i++)
		{
			if (rgbw == g_color_table[i].rgbw)
			{
				color_name = g_color_table[i].name;
				break;
			}
		}
		const char* line_prefix = first_output_line ? "\r\n211-" : "211-";

		if (color_name != nullptr)
		{
			std::string display_name = color_name;
			for (char& character : display_name)
			{
				character = (char)tolower((unsigned char)character);
			}
			display_name[0] = (char)toupper((unsigned char)display_name[0]);
			(void)snprintf(line, sizeof(line),
				"%sLampe %d: %s | Helligkeit %d%% | DMX R=%u G=%u B=%u W=%u",
				line_prefix, lamp->number, display_name.c_str(), lamp->brightness, red, green, blue, white);
		}
		else
		{
			(void)snprintf(line, sizeof(line),
				"%sLampe %d: RGBW 0x%08X | Helligkeit %d%% | DMX R=%u G=%u B=%u W=%u",
				line_prefix, lamp->number, rgbw, lamp->brightness, red, green, blue, white);
		}
		first_output_line = false;
		addLine(reply, line);
	}
	addLine(reply, "211 End");
}


/* BLACKOUT */
static void cmdBlackout(const Args_t& args, ServerReply_t* reply)
{
	if (!args.empty())
	{
		addLine(reply, "501 Bad parameter, BLACKOUT has no parameters");
		return;
	}
	addChangeResult(reply, lampsBlackout(), "200 OK");
}


/* FADE <lampe> <helligkeit> <zeit> */
static void cmdFade(const Args_t& args, ServerReply_t* reply)
{
#if (DRCP_SUPPORT_FADE == 0)
	(void)args;
	addLine(reply, "502 Command not implemented");
#else
	int  brightness = 0;
	long time_ms    = 0;

	if (args.size() != 3)
	{
		addLine(reply, "501 Bad parameter, use FADE <lamp> <brightness> <time_ms>");
		return;
	}
	if (!isValidLampSyntax(args[0]))
	{
		addLine(reply, "501 Bad parameter, lamp must be 1-6 or a lamp name");
		return;
	}
	if (!parseBrightness(args[1], &brightness))
	{
		addLine(reply, "501 Bad parameter, brightness must be 0-100");
		return;
	}
	if (!parseDecimal(args[2], 5, &time_ms) || (time_ms < MIN_TIME_MS) || (time_ms > MAX_TIME_MS))
	{
		addLine(reply, "501 Bad parameter, time must be 0-60000");
		return;
	}

	Lamp_t* lamp = findLamp(args[0]);
	if (lamp == nullptr)
	{
		addLine(reply, "550 No such lamp");
		return;
	}

	addChangeResult(reply, lampsFade(lamp, brightness, (unsigned long)time_ms), "200 Fade started");
#endif
}


/* INFO */
static void cmdInfo(const Args_t& args, ServerReply_t* reply)
{
	if (!args.empty())
	{
		addLine(reply, "501 Bad parameter, INFO has no parameters");
		return;
	}

	addLine(reply, "\r\n211-" DRCP_VERSION);
	addLine(reply, "211-Lamps " + std::to_string(lampsCount()));
	addLine(reply, lampsInterfaceOk() ? "211-Interface OK" : "211-Interface MISSING");
#if (DRCP_SUPPORT_FADE == 0)
	addLine(reply, "211-Commands HELO LIST SET DIM GET BLACKOUT INFO NOOP QUIT");
#else
	addLine(reply, "211-Commands HELO LIST SET DIM GET BLACKOUT FADE INFO NOOP QUIT");
#endif
	addLine(reply, "211 End");
}


/* NOOP */
static void cmdNoop(const Args_t& args, ServerReply_t* reply)
{
	if (!args.empty())
	{
		addLine(reply, "501 Bad parameter, NOOP has no parameters");
		return;
	}
	addLine(reply, "200 OK");
}


/* QUIT */
static void cmdQuit(const Args_t& args, ServerReply_t* reply)
{
	if (!args.empty())
	{
		addLine(reply, "501 Bad parameter, QUIT has no parameters");
		return;
	}
	addLine(reply, "221 Bye");
	reply->close_connection = true;
}


/*************************************************** STATIC FUNCTIONS ***************************************************/
static void addLine(ServerReply_t* reply, const std::string& line)
{
	reply->lines.push_back(line);
}


/* SET, DIM, BLACKOUT, FADE: Interface fehlt -> Zustand trotzdem gespeichert, aber 451 */
static void addChangeResult(ServerReply_t* reply, bool sent_to_dmx, const char* ok_text)
{
	addLine(reply, sent_to_dmx ? ok_text : "451 DMX interface not available, value stored");
}


/* Zerlegt die Zeile an Leerzeichen/Tabs. Liefert die Anzahl der Parameter (ohne Befehl). */
static size_t splitArgs(const char* line, std::string* cmd, Args_t* args)
{
	size_t count = 0;
	const char* p = line;

	cmd->clear();
	args->clear();

	while (*p != '\0')
	{
		while ((*p == ' ') || (*p == '\t'))
		{
			p++;
		}
		if (*p == '\0')
		{
			break;
		}

		const char* start = p;
		while ((*p != '\0') && (*p != ' ') && (*p != '\t'))
		{
			p++;
		}

		std::string token(start, (size_t)(p - start));
		if (cmd->empty())
		{
			*cmd = token;
		}
		else
		{
			count++;
			if (args->size() < MAX_ARGS)
			{
				args->push_back(token);
			}
		}
	}
	return count;
}


static void convertToUpper(std::string* str)
{
	for (size_t i = 0; i < str->size(); i++)
	{
		(*str)[i] = (char)toupper((unsigned char)(*str)[i]);
	}
}


/* Dezimalzahl ohne Vorzeichen, hoechstens max_digits Ziffern */
static bool parseDecimal(const std::string& str, size_t max_digits, long* value)
{
	if (str.empty() || (str.size() > max_digits))
	{
		return false;
	}
	for (size_t i = 0; i < str.size(); i++)
	{
		if (!isdigit((unsigned char)str[i]))
		{
			return false;
		}
	}
	*value = strtol(str.c_str(), nullptr, 10);
	return true;
}


/* helligkeit = Dezimalzahl 0 bis 100 [ "%" ] */
static bool parseBrightness(const std::string& str, int* brightness)
{
	std::string digits = str;
	long value = 0;

	if (!digits.empty() && (digits.back() == '%'))
	{
		digits.pop_back();
	}
	if (!parseDecimal(digits, 3, &value) || (value < MIN_BRIGHTNESS) || (value > MAX_BRIGHTNESS))
	{
		return false;
	}
	*brightness = (int)value;
	return true;
}


/* farbe = farbname / "0x" + 8 Hex-Ziffern. Rueckgabe: nullptr = ok, sonst fertige 501 Antwort */
static const char* parseColor(const std::string& str, uint32_t* rgbw)
{
	if ((str.size() >= 2) && (str[0] == '0') && ((str[1] == 'x') || (str[1] == 'X')))
	{
		if (str.size() != 10)
		{
			return "501 Bad parameter, RGBW needs 8 hex digits";
		}
		for (size_t i = 2; i < str.size(); i++)
		{
			if (!isxdigit((unsigned char)str[i]))
			{
				return "501 Bad parameter, RGBW needs 8 hex digits";
			}
		}
		*rgbw = (uint32_t)strtoul(str.c_str() + 2, nullptr, 16);
		return nullptr;
	}

	std::string upper = str;
	convertToUpper(&upper);

	for (size_t i = 0; i < sizeof(g_color_table) / sizeof(g_color_table[0]); i++)
	{
		if (upper == g_color_table[i].name)
		{
			*rgbw = g_color_table[i].rgbw;
			return nullptr;
		}
	}
	return "501 Bad parameter, unknown color";
}


/* lampe = Nummer 1..6 oder Lampenname. Nur Syntax, ob es sie gibt prueft findLamp() (-> 550) */
static bool isValidLampSyntax(const std::string& str)
{
	long number = 0;

	if (!str.empty() && isdigit((unsigned char)str[0]))
	{
		return parseDecimal(str, 1, &number) && (number >= LAMP_MIN) && (number <= LAMP_MAX);
	}
	return lampsIsValidName(str.c_str());
}


static Lamp_t* findLamp(const std::string& str)
{
	if (!str.empty() && isdigit((unsigned char)str[0]))
	{
		return lampsGetByNumber(atoi(str.c_str()));
	}
	return lampsGetByName(str.c_str());
}


/* name = 1 bis 32 Zeichen aus A-Z a-z 0-9 - _ */
static bool isValidClientName(const std::string& str)
{
	if (str.empty() || (str.size() > DRCP_CLIENT_NAME_MAX_LEN))
	{
		return false;
	}
	for (size_t i = 0; i < str.size(); i++)
	{
		unsigned char c = (unsigned char)str[i];
		if (!isalnum(c) && (c != '-') && (c != '_'))
		{
			return false;
		}
	}
	return true;
}
