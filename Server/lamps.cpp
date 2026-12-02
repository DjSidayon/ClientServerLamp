#include "lamps.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <chrono>

/* Function prototypes */
static Lamp_t*            lampByIndex(int number);
static bool               ensureDmxInit(void);
static bool               outputAll(void);
static unsigned char      channelValue(uint32_t rgbw, int shift, int brightness);
static void               logLamp(const Lamp_t* lamp, const char* reason);
static unsigned long long nowMs(void);

/* Global variables */
static Lamp_t        g_lamps[LAMP_MAX];
static DmxDllAccess* g_dmx = nullptr;
static bool          g_last_output_ok = false;


void lampsInit(DmxDllAccess* dmx)
{
    g_dmx = dmx;
    (void)memset(g_lamps, 0, sizeof(g_lamps));

    /* RFC: nach dem Start sind alle Lampen aus (Farbe AUS, alle Kanaele 0) */
    for (int i = 0; i < LAMP_MAX; i++)
    {
        g_lamps[i].number     = i + 1;
        g_lamps[i].rgbw       = 0x00000000u;
        g_lamps[i].brightness = 100;
    }

    static const int start_channels[] = { 1, 5, 20 };
    static const char* names[] = { "links", "mitte", "rechts" };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
    {
        Lamp_t* lamp = &g_lamps[i];
        lamp->configured = true;
        lamp->start_channel = start_channels[i];
        strncpy_s(lamp->name, sizeof(lamp->name), names[i], _TRUNCATE);
        printf("lamps: Lampe %d '%s' -> Kanaele %d-%d\n",
            lamp->number, lamp->name, lamp->start_channel, lamp->start_channel + LAMP_CHANNELS - 1);
    }

    (void)outputAll();
}


int lampsCount(void)
{
    int count = 0;

    for (int i = 0; i < LAMP_MAX; i++)
    {
        if (g_lamps[i].configured)
        {
            count++;
        }
    }
    return count;
}


Lamp_t* lampsGetByNumber(int number)
{
    Lamp_t* lamp = lampByIndex(number);

    return ((lamp != nullptr) && lamp->configured) ? lamp : nullptr;
}


Lamp_t* lampsGetByName(const char* name)
{
    for (int i = 0; i < LAMP_MAX; i++)
    {
        if (g_lamps[i].configured && (_stricmp(g_lamps[i].name, name) == 0))
        {
            return &g_lamps[i];
        }
    }
    return nullptr;
}


/* lampenname = Buchstabe, dann 0 bis 15 Zeichen aus A-Z a-z 0-9 - _ */
bool lampsIsValidName(const char* name)
{
    size_t len = strlen(name);

    if ((len == 0) || (len > LAMP_NAME_MAX_LEN) || !isalpha((unsigned char)name[0]))
    {
        return false;
    }

    for (size_t i = 1; i < len; i++)
    {
        unsigned char c = (unsigned char)name[i];
        if (!isalnum(c) && (c != '-') && (c != '_'))
        {
            return false;
        }
    }
    return true;
}


bool lampsSet(Lamp_t* lamp, uint32_t rgbw, int brightness)
{
    lamp->fading     = false;   /* SET bricht laufenden Fade ab */
    lamp->rgbw       = rgbw;
    lamp->brightness = brightness;

    bool ok = outputAll();
    logLamp(lamp, "SET");
    return ok;
}


bool lampsDim(Lamp_t* lamp, int brightness)
{
    lamp->fading     = false;   /* DIM bricht laufenden Fade ab */
    lamp->brightness = brightness;

    bool ok = outputAll();
    logLamp(lamp, "DIM");
    return ok;
}


bool lampsBlackout(void)
{
    /* RFC: Helligkeit aller Lampen 0, Farben bleiben gespeichert, Fades stoppen */
    for (int i = 0; i < LAMP_MAX; i++)
    {
        g_lamps[i].fading     = false;
        g_lamps[i].brightness = 0;
    }

    bool ok = outputAll();
    printf("DMX >> BLACKOUT: alle Lampen, alle Kanaele 0%s\n", ok ? "" : "   [Interface fehlt, nur gespeichert]");
    return ok;
}


bool lampsFade(Lamp_t* lamp, int brightness, unsigned long time_ms)
{
    if (time_ms == 0)
    {
        return lampsDim(lamp, brightness);
    }

    /* neues FADE bricht laufenden Fade ab und startet bei der aktuellen Helligkeit */
    lamp->fading           = true;
    lamp->fade_from        = lamp->brightness;
    lamp->fade_to          = brightness;
    lamp->fade_start_ms    = nowMs();
    lamp->fade_duration_ms = time_ms;

    printf("DMX >> Lampe %d FADE %d%% -> %d%% in %lu ms\n", lamp->number, lamp->fade_from, lamp->fade_to, time_ms);

    return outputAll();
}


/* Fades weiterrechnen. Laeuft auch ohne verbundenen Client weiter (RFC). */
void lampsTick(void)
{
    bool changed = false;
    unsigned long long now = nowMs();

    for (int i = 0; i < LAMP_MAX; i++)
    {
        Lamp_t* lamp = &g_lamps[i];

        if (!lamp->fading)
        {
            continue;
        }

        unsigned long long elapsed = now - lamp->fade_start_ms;
        int new_brightness;

        if (elapsed >= lamp->fade_duration_ms)
        {
            new_brightness = lamp->fade_to;
            lamp->fading   = false;
        }
        else
        {
            new_brightness = lamp->fade_from +
                (int)(((long long)(lamp->fade_to - lamp->fade_from) * (long long)elapsed) / (long long)lamp->fade_duration_ms);
        }

        if (new_brightness != lamp->brightness)
        {
            lamp->brightness = new_brightness;
            changed = true;
        }

        if (!lamp->fading)
        {
            logLamp(lamp, "FADE fertig");
        }
    }

    if (changed)
    {
        (void)outputAll();
    }
}


/* Fuer INFO: aktuellen Stand nochmal senden (gleiche Werte, harmlos) und so pruefen, ob das Interface antwortet */
bool lampsInterfaceOk(void)
{
    return outputAll();
}


/*************************************************** STATIC FUNCTIONS ***************************************************/
static Lamp_t* lampByIndex(int number)
{
    if ((number < LAMP_MIN) || (number > LAMP_MAX))
    {
        return nullptr;
    }
    return &g_lamps[number - 1];
}


/* Interface fehlt beim Start? Dann bei jeder Aenderung nochmal versuchen. */
static bool ensureDmxInit(void)
{
    if (g_dmx == nullptr)
    {
        return false;
    }

    if (!g_dmx->IsInit())
    {
        if (!g_dmx->Init())
        {
            return false;
        }
        g_last_output_ok = true;
    }
    return true;
}


/*
 * Schickt immer die Kanalwerte ALLER Lampen. Damit bekommt das Interface automatisch
 * wieder den vollstaendigen Stand, sobald es nach einem Ausfall wieder da ist (RFC: Error Recovery).
 */
static bool outputAll(void)
{
    int kvp[LAMP_MAX * LAMP_CHANNELS * 2];
    int count = 0;

    if (!ensureDmxInit())
    {
        g_last_output_ok = false;
        return false;
    }

    for (int i = 0; i < LAMP_MAX; i++)
    {
        const Lamp_t* lamp = &g_lamps[i];
        if (!lamp->configured)
        {
            continue;
        }

        const int shifts[LAMP_CHANNELS] = { 24, 16, 8, 0 };   /* R, G, B, W */
        for (int c = 0; c < LAMP_CHANNELS; c++)
        {
            kvp[count * 2]     = lamp->start_channel + c;
            kvp[count * 2 + 1] = channelValue(lamp->rgbw, shifts[c], lamp->brightness);
            count++;
        }
    }

    g_last_output_ok = g_dmx->SetChannelValue(kvp, count);
    return g_last_output_ok;
}


/* RFC: Kanalwert = Farbe x Helligkeit / 100, abgerundet */
static unsigned char channelValue(uint32_t rgbw, int shift, int brightness)
{
    unsigned int color = (rgbw >> shift) & 0xFFu;
    return (unsigned char)((color * (unsigned int)brightness) / 100u);
}


static void logLamp(const Lamp_t* lamp, const char* reason)
{
    printf("DMX >> %-12s Lampe %d  Kanaele %3d-%-3d  R=%3u G=%3u B=%3u W=%3u%s\n",
        reason, lamp->number, lamp->start_channel, lamp->start_channel + LAMP_CHANNELS - 1,
        channelValue(lamp->rgbw, 24, lamp->brightness),
        channelValue(lamp->rgbw, 16, lamp->brightness),
        channelValue(lamp->rgbw,  8, lamp->brightness),
        channelValue(lamp->rgbw,  0, lamp->brightness),
        g_last_output_ok ? "" : "   [Interface fehlt, nur gespeichert]");
}


static unsigned long long nowMs(void)
{
    return (unsigned long long)std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
