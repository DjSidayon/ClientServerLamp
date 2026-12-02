# Server DRCP/1.0 – Integration

Die DRCP-Funktionen aus `Server/` sind jetzt in den Server eingebunden:

- `server_commands.cpp` verarbeitet vollständige Befehlszeilen, Sitzungszustände und RFC-Antwortcodes.
- `lamps.cpp` lädt `lampen.txt`, verwaltet den Lampenzustand und steuert SET, DIM, GET, BLACKOUT sowie FADE.
- `ServerCallbackHandler` übergibt empfangene Bytes an die DRCP-Auswertung, sendet mehrzeilige Antworten gebündelt und aktualisiert Fades/Idle-Timeout über `Tick()`.
- `Communication` und `TCPLayer` halten den Listener verfügbar, geben `421 Busy` an weitere Verbindungen zurück und können die letzte Antwort vor dem Schließen senden.
- Der Client sendet eingegebene Befehle mit CRLF.

## Start und Tests

`Server.exe` lädt `lampen.txt` standardmäßig neben der EXE, aus dem übergeordneten Projektordner oder aus `Server/`. Ein abweichender Pfad kann als erstes Argument angegeben werden. `Client.exe <serveradresse>` verbindet auf Port 8000.

Die RFC-Szenarien stehen in [RFC_Entwurf.pdf](./RFC_Entwurf.pdf), die Client-Befehle und ein Beispiel für Szenario 1 in [README.md](./README.md#drcp-server-testen). Ohne verfügbares DMX-Interface liefern SET, DIM und BLACKOUT `451 DMX interface not available, value stored`; GET zeigt den gespeicherten Zustand weiterhin an. Der Idle-Timeout beträgt 300 Sekunden.

Für reale DMX-Ausgabe müssen `DMX510.DLL` und `MPUSBAPI.DLL` passend zur Architektur neben der Server-EXE liegen. `lampen.txt` enthält die drei RFC-Lampen `links`, `mitte` und `rechts`.

Ein früherer separater Hardwaretest mit der echten `Server.exe` bestätigte die drei Szenarien; dabei gab es bei einem einzelnen `SET mitte` ohne Hardware einen einmaligen `200 OK`-Rückgabewert der DMX-DLL. In neun weiteren Versuchen kam wie erwartet `451`. Dieser DLL-Ausreißer hängt nicht von der DRCP-Zustandsverwaltung ab.
