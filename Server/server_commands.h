#ifndef SERVER_COMMANDS_H_
#define SERVER_COMMANDS_H_

#include <string>
#include <vector>

/*
 * DRCP/1.0 Befehlsauswertung am Server (RFC: Commands, Replies, Sequence, State Diagrams).
 *
 * - sammelt die TCP Daten in einem Zeilenpuffer (CRLF oder nur LF, max 200 Zeichen)
 * - wertet pro vollstaendiger Zeile genau einen Befehl aus
 * - prueft Zustand (WARTE_AUF_HELO / BEREIT) und Parameter
 * - fuehrt den Befehl ueber lamps.h aus und erzeugt genau eine Antwort mit Code
 */

#define DRCP_VERSION              "DRCP/1.0"
#define DRCP_MAX_LINE_LEN         (200)   /* inkl. CRLF */
#define DRCP_CLIENT_NAME_MAX_LEN  (32)

#ifndef DRCP_IDLE_TIMEOUT_S
#define DRCP_IDLE_TIMEOUT_S       (300)   /* 300 s ohne Befehl -> 421 Timeout */
#endif

#ifndef DRCP_SUPPORT_FADE
#define DRCP_SUPPORT_FADE         (1)     /* 0 -> FADE antwortet mit 502 */
#endif

/* Fertige Antwortzeilen (ohne CRLF), damit sie ueberall gleich lauten */
#define REPLY_220_READY           "220 " DRCP_VERSION " DMX server ready"
#define REPLY_421_BUSY            "421 Busy, another client is connected"
#define REPLY_421_TIMEOUT         "421 Timeout"
#define REPLY_421_SHUTDOWN        "421 Server shutting down"

typedef enum
{
	SESSION_WAIT_FOR_HELO = 0,      /* WARTE_AUF_HELO */
	SESSION_READY                   /* BEREIT */
} SessionState_t;

typedef struct
{
	std::vector<std::string> lines;     /* Antwortzeilen ohne CRLF */
	bool close_connection;              /* true nach 221 Bye */
} ServerReply_t;

/* Function prototypes */
void           serverCmdsNewSession(void);                            /* bei neuer / verlorener Verbindung */
ServerReply_t  serverCmdsFeed(const char* data, unsigned len);        /* rohe TCP Daten -> Antworten */
ServerReply_t  evaluateServerCmd(const char* line);                   /* genau eine Befehlszeile */
SessionState_t serverCmdsGetState(void);
const char*    serverCmdsGetClientName(void);

#endif /* SERVER_COMMANDS_H_ */
