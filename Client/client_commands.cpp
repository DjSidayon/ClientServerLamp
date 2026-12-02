#include "client_commands.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

static ClientCmdParams_t g_client_cmds;
static bool isValidLamp(const std::string &lamp);
static bool isValidDecimal(const std::string &value, size_t maxDigits, long maxValue);
static bool isValidBrightness(const std::string &brightness);
static bool isValidColor(const std::string &color);
static bool isValidClientName(const std::string &name);
static bool copyToken(char *destination, size_t capacity, const std::string &value);


static bool isValidLamp(const std::string &lamp)
{
    if (lamp.empty())
    {
        return false;
    }

    if (std::isdigit(static_cast<unsigned char>(lamp[0])))
    {
        return ((lamp.size() == 1) && (lamp[0] >= '1') && (lamp[0] <= '6'));
    }

    if (lamp.size() > 16 || !std::isalpha(static_cast<unsigned char>(lamp[0])))
    {
        return false;
    }

    for (char character : lamp)
    {
        unsigned char value = static_cast<unsigned char>(character);
        if (!std::isalnum(value) && (character != '-') && (character != '_'))
        {
            return false;
        }
    }
    return true;
}

static bool isValidDecimal(const std::string &value, size_t maxDigits, long maxValue)
{
    if (value.empty() || (value.size() > maxDigits))
    {
        return false;
    }
    for (char character : value)
    {
        if (!std::isdigit(static_cast<unsigned char>(character)))
        {
            return false;
        }
    }
    return std::strtol(value.c_str(), nullptr, 10) <= maxValue;
}

static bool isValidBrightness(const std::string &brightness)
{
    std::string digits = brightness;
    if ((!digits.empty()) && (digits.back() == '%'))
    {
        digits.pop_back();
    }
    return isValidDecimal(digits, 3, 100);
}

static bool isValidColor(const std::string &color)
{
    std::string upper = color;
    static const char *colors[] = { "ROT", "GRUEN", "BLAU", "WEISS", "GELB", "CYAN", "MAGENTA", "AUS" };

    for (char &character : upper)
    {
        character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
    }

    for (const char *knownColor : colors)
    {
        if (upper == knownColor)
        {
            return true;
        }
    }

    if ((color.size() != 10) || (color[0] != '0') || ((color[1] != 'x') && (color[1] != 'X')))
    {
        return false;
    }

    for (size_t i = 2; i < color.size(); ++i)
    {
        if (!std::isxdigit(static_cast<unsigned char>(color[i])))
        {
            return false;
        }
    }
    return true;
}

static bool isValidClientName(const std::string &name)
{
    if (name.empty() || name.size() > 32)
    {
        return false;
    }
    for (char character : name)
    {
        unsigned char value = static_cast<unsigned char>(character);
        if (!std::isalnum(value) && (character != '-') && (character != '_'))
        {
            return false;
        }
    }
    return true;
}

static bool copyToken(char *destination, size_t capacity, const std::string &value)
{
    if (value.size() >= capacity)
    {
        return false;
    }

    std::memcpy(destination, value.c_str(), value.size() + 1);
    return true;
}

void evaluateCmds(const char* cmds)
{
    (void)std::memset(&g_client_cmds, 0, sizeof(g_client_cmds));
    std::istringstream input(cmds);
    std::vector<std::string> tokens;
    std::string token;
    bool valid = false;

    if (cmds == nullptr)
    {
        return;
    }

    while (input >> token)
    {
        tokens.push_back(token);
    }

    if (tokens.empty())
    {
        return;
    }

    std::string command = tokens[0];
    for (char &character : command)
    {
        character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
    }

    if (!copyToken(g_client_cmds.cmd, sizeof(g_client_cmds.cmd), command))
    {
        return;
    }

    if ((command == "HELO") && (tokens.size() == 3))
    {
        valid = copyToken(g_client_cmds.version, sizeof(g_client_cmds.version), tokens[1]) &&
                copyToken(g_client_cmds.user, sizeof(g_client_cmds.user), tokens[2]);
    }
    else if ((command == "SET") && (tokens.size() == 3 || tokens.size() == 4))
    {
        valid = copyToken(g_client_cmds.lamp, sizeof(g_client_cmds.lamp), tokens[1]) &&
                copyToken(g_client_cmds.color, sizeof(g_client_cmds.color), tokens[2]);

        if (valid && (tokens.size() == 4))
        {
            valid = copyToken(g_client_cmds.brightness, sizeof(g_client_cmds.brightness), tokens[3]);
        }
    }
    else if ((command == "DIM") && (tokens.size() == 3))
    {
        valid = copyToken(g_client_cmds.lamp, sizeof(g_client_cmds.lamp), tokens[1]) &&
                copyToken(g_client_cmds.brightness, sizeof(g_client_cmds.brightness), tokens[2]);
    }
    else if ((command == "GET") && (tokens.size() == 1 || tokens.size() == 2))
    {
        valid = (tokens.size() == 1) ||
                copyToken(g_client_cmds.lamp, sizeof(g_client_cmds.lamp), tokens[1]);
    }
    else if ((command == "FADE") && (tokens.size() == 4))
    {
        valid = copyToken(g_client_cmds.lamp, sizeof(g_client_cmds.lamp), tokens[1]) &&
                copyToken(g_client_cmds.brightness, sizeof(g_client_cmds.brightness), tokens[2]) &&
                copyToken(g_client_cmds.time_ms, sizeof(g_client_cmds.time_ms), tokens[3]);
    }
    else if (((command == "LIST") || (command == "BLACKOUT") || (command == "INFO") || (command == "NOOP") || (command == "QUIT")) &&
             (tokens.size() == 1))
    {
        valid = true;
    }

    if (valid && (command == "HELO"))
    {
        std::string version = g_client_cmds.version;
        for (char &character : version)
        {
            character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
        }
        valid = (version == "DRCP/1.0") && isValidClientName(g_client_cmds.user);
    }
    else if (valid && (command == "SET"))
    {
        valid = isValidLamp(g_client_cmds.lamp) && isValidColor(g_client_cmds.color) &&
                (g_client_cmds.brightness[0] == '\0' || isValidBrightness(g_client_cmds.brightness));
    }
    else if (valid && (command == "DIM"))
    {
        valid = isValidLamp(g_client_cmds.lamp) && isValidBrightness(g_client_cmds.brightness);
    }
    else if (valid && (command == "GET") && (g_client_cmds.lamp[0] != '\0'))
    {
        valid = isValidLamp(g_client_cmds.lamp);
    }
    else if (valid && (command == "FADE"))
    {
        valid = isValidLamp(g_client_cmds.lamp) && isValidBrightness(g_client_cmds.brightness) &&
                isValidDecimal(g_client_cmds.time_ms, 5, 60000);
    }

    g_client_cmds.valid_params = valid;
}

ClientCmdParams_t* getClientCmds(void)
{
    return &g_client_cmds;
}
