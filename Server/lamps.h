#ifndef LAMPS_H_
#define LAMPS_H_

#include <stdint.h>
#include "DmxDllAccess.h"

/*
 * Lampenverwaltung des DRCP Servers (RFC: "Communication Model", "Lampenliste").
 *
 * - liest die Lampenliste (lampen.txt) beim Start
 * - merkt sich pro Lampe Farbe (RGBW) und Helligkeit
 * - rechnet daraus die vier DMX Kanalwerte (Farbe x Helligkeit / 100, abgerundet)
 * - schickt die Werte an das DMX Interface
 * - FADE: Helligkeit gleichmaessig ueber eine Zeit aendern (laeuft ueber lampsTick())
 *
 * Kanalnummern kennt nur dieses Modul, nie der Client.
 */

#define LAMP_MIN               (1)
#define LAMP_MAX               (6)
#define LAMP_CHANNELS          (4)     /* R, G, B, W */
#define START_CHANNEL_MIN      (1)
#define START_CHANNEL_MAX      (509)   /* 509..512 passt gerade noch ins Universum */
#define LAMP_NAME_MAX_LEN      (16)    /* Buchstabe + 0..15 Zeichen */

typedef struct
{
	bool     configured;                    /* steht in der Lampenliste */
	int      number;                        /* 1..6 */
	int      start_channel;                 /* 1..509 */
	char     name[LAMP_NAME_MAX_LEN + 1];
	uint32_t rgbw;                          /* 0xRRGGBBWW */
	int      brightness;                    /* 0..100 */

	/* FADE */
	bool     fading;
	int      fade_from;
	int      fade_to;
	unsigned long long fade_start_ms;
	unsigned long      fade_duration_ms;
} Lamp_t;

/* Function prototypes */
void    lampsInit(DmxDllAccess* dmx);
int     lampsLoadFile(const char* path);        /* liefert Anzahl gueltiger Lampen */
int     lampsCount(void);
Lamp_t* lampsGetByNumber(int number);           /* nullptr, wenn nicht in der Liste */
Lamp_t* lampsGetByName(const char* name);       /* Gross/Kleinschreibung egal */
bool    lampsIsValidName(const char* name);

/* Rueckgabe: true = ans Licht gesendet, false = nur gespeichert (Interface fehlt -> 451) */
bool    lampsSet(Lamp_t* lamp, uint32_t rgbw, int brightness);
bool    lampsDim(Lamp_t* lamp, int brightness);
bool    lampsBlackout(void);
bool    lampsFade(Lamp_t* lamp, int brightness, unsigned long time_ms);

void    lampsTick(void);                        /* zyklisch aufrufen (Fades) */
bool    lampsInterfaceOk(void);

#endif /* LAMPS_H_ */
