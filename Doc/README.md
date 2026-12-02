# Projektstruktur
MME2019.sln \
├── Network/   gemeinsame TCP- und Kommunikationsschicht \
├── Client/    Client-Anwendung \
├── Server/    Server-Anwendung mit DMX-Anbindung \
└── DMX/       eigenständiges DMX-DLL-Testprogramm

# Aufgaben der Projekte
•	Network bildet die gemeinsame Kommunikationsbasis. TCPLayer kümmert sich um TCP-Verbindungen und Sockets. Darauf setzt Communication auf: Es verwaltet Nachrichten, Callbacks und einen Worker-Thread. OS_depend enthält betriebssystemspezifische Teile. \
•	Client verbindet sich über Communication mit einem Server auf Port 8000. Der Servername wird als Kommandozeilenargument erwartet. \
•	Server startet ebenfalls auf Port 8000 und verwendet einen ServerCallbackHandler, um auf Verbindungen und Nachrichten zu reagieren. Dieser Handler ist außerdem mit der DMX-Steuerung verbunden. \
•	DMX ist ein separates Konsolenprogramm zum direkten Ansteuern von DMX-Kanälen. DmxDllAccess lädt dafür zur Laufzeit DMX510.dll.

# Abhängigkeiten und Nachrichtenfluss
Client und Server verwenden beide Network. Der Kommunikationsfluss ist damit grob: \
![alt text](image.png)\
Der Network-Ordner enthält zusätzlich eine eigene main.cpp mit einem einfachen Client-/Server-Beispiel. Sie ist jedoch nicht in allen Build-Konfigurationen aktiv; in Release|Win32 ist sie ausgeschlossen. Die eigentlichen **Anwendungseinstiegspunkte** liegen in **Client\Client.cpp** und **Server\Server.cpp**.

## DRCP-Server testen

Der Server bindet die DRCP-Befehlsauswertung und die Lampenverwaltung ein. `lampen.txt` wird standardmäßig neben der Server-EXE gesucht; alternativ kann der Pfad als erstes Argument angegeben werden. Der Client erwartet die Serveradresse:

```text
Server.exe [pfad\zu\lampen.txt]
Client.exe <serveradresse>
```

Im Client lassen sich die Befehle aus `RFC_Entwurf.pdf` direkt eingeben. Jede Eingabe wird als DRCP-Zeile mit CRLF gesendet. Ein möglicher Ablauf für Szenario 1:

```text
HELO DRCP/1.0 laptop1
LIST
SET 1 ROT 50
SET mitte 0xFFFF0000
GET
DIM 1 100
BLACKOUT
QUIT
```

Ohne angeschlossenes DMX-Interface antworten SET/DIM/BLACKOUT mit `451`; die Werte bleiben gespeichert und sind mit GET sichtbar. Szenario 2 kann mit ungültigen HELO-/SET-Befehlen sowie `DIMM 1 50` durchgespielt werden. Für Szenario 3 zwei Clients verbinden: der zweite erhält `421 Busy`; eine inaktive erste Verbindung wird nach 300 Sekunden mit `421 Timeout` geschlossen.

