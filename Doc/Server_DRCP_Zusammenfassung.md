# Server DRCP/1.0 – Zusammenfassung der Änderungen

Ich habe den Server noch einmal mit der echten `Server.exe` getestet. Ohne angeschlossenes DMX510 antworten SET, DIM und BLACKOUT erwartungsgemäß mit `451` statt `200 OK`. Sonst entspricht das Ergebnis den drei Szenarien im RFC.

Für den Test habe ich eine frische Kopie gebaut: aktueller Repo-Stand, die 5 neuen Dateien und der Patch. Der Patch ließ sich ohne Konflikte anwenden, alle 4 Projekte bauen ohne Fehler. Dazu kamen die echte `DMX510.DLL`, `MPUSBAPI.DLL` und `lampen.txt` neben die exe.

## Ergebnis mit der echten Server.exe

| Szenario | Ergebnis |
|---|---|
| **1** | Alles wie im RFC. Ohne Hardware antworten SET, DIM und BLACKOUT mit `451 DMX interface not available, value stored`, GET liefert trotzdem den gespeicherten Stand |
| **2** | Alle Fehlercodes wie im RFC (503, 505, 550, 501 ×3, 500, 451), INFO zeigt `Interface MISSING` |
| **3** | Mit dem echten 300-s-Timeout: `421 Busy` für B, nach **300,0 s** `421 Timeout` an A, dann kann B sich verbinden und `GET 1` liefert `0xFF000000 50` (der Stand bleibt erhalten) |

**Ausreißer der DLL:** Im ersten Lauf bekam ein einzelnes `SET mitte` ohne Hardware `200 OK`. Das kommt direkt aus dem Rückgabewert von `SetLevel()` in der DLL. In 9 weiteren Versuchen kam immer `451`, und das Original-`DMX.exe` bekam bei 256 von 256 Aufrufen „error setting values“. Mit angeschlossener Hardware sollte das keine Rolle spielen. Am anderen Rechner trotzdem darauf achten.

## Was sich in welchem Ordner ändert

**`Server/`: neue Dateien (im Repo, noch nicht committet)**
- `commands.h/.cpp`: Gegenstück zum Client-`commands`. Zeilenpuffer, Zustände HELO/BEREIT, Prüfung der Parameter, alle Antwortcodes
- `lamps.h/.cpp`: Lampenliste, Farbe × Helligkeit → DMX-Werte, FADE, BLACKOUT, Erkennung ob das Interface fehlt
- `lampen.txt`: Lampenliste aus dem RFC

**`Server/`: bestehende Dateien (noch einzubauen)**
- `ServerCallbackHandler.h/.cpp`: Statt Echo jetzt DRCP. Neu sind `Tick()` für FADE und den 300-s-Timeout und `Shutdown()` für 421. Mehrzeilige Antworten gehen als ein Telegramm raus
- `Server.cpp`: lädt `lampen.txt` (oder den Pfad aus `argv[1]`), setzt die Busy-Meldung, ruft `Tick()` in der Schleife auf, Ctrl+C → `421 Server shutting down`
- `DmxDllAccess.h/.cpp`: neu `IsInit()`; kein Absturz mehr, wenn das Interface fehlt; Kanäle 511 und 512 werden jetzt mitgesendet
- `Server.vcxproj` + `.filters`: die 4 neuen Dateien aufnehmen

**`Network/`: bestehende Dateien (noch einzubauen)**
- `Communication.h/.cpp`: neu `CloseConnection(letzteAntwort)`, das Antwort und Schließen in einem Schritt erledigt, und `SetBusyMessage()`. Der Worker leert die Sende-Queue komplett und hängt kein `'\0'` mehr an
- `TCPLayer.h/.cpp`: Der Listen-Socket bleibt offen, solange ein Client verbunden ist, damit ein zweiter Client `421 Busy` bekommt. `recv` lässt Platz für die abschließende 0

**`Client/`: bestehende Datei (noch einzubauen)**
- `Client.cpp`: hängt `\r\n` an jeden Befehl an. Ohne das wertet der Server laut RFC nichts aus

## So prüfst du es am anderen Rechner
1. Die 5 neuen Dateien aus `Server/` und die Änderungen an den bestehenden Dateien übernehmen.
2. Bauen (Debug, x86).
3. `DMX510.DLL`, `MPUSBAPI.DLL` (aus `Release/`) und `lampen.txt` neben die `Server.exe` legen.
4. Mit angeschlossenem DMX510 starten und mit telnet/netcat oder dem Client Szenario 1 durchspielen. Dann muss statt `451` jeweils `200 OK` kommen, und die Server-Konsole zeigt die Kanalwerte (`DMX >> SET Lampe 1 Kanaele 1-4 R=127 …`).

Der Patch für die bestehenden Dateien liegt (nur auf dem Testrechner, in einem temporären Ordner) unter:
`C:\Users\sidayd\AppData\Local\Temp\claude\10fa0d1b204decd3\b1f153b7-0559-4705-bde0-5fde3bfc80b6\scratchpad\server_integration.patch`
