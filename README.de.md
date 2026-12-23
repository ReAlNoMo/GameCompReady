# GameCompReady

**Ein Windows-Launcher für Competitive Gaming mit Fokus auf FACEIT und Counter-Strike 2.**

[English](README.md) · [Anleitung](Native/Full/Anleitung.md) · [Fehler melden](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml)

Speichere dein Spiel, den Sprachchat und deine Windows-Werkzeuge in einem Profil. Starte die Sitzung mit **RUN**. Wenn FACEIT Anti-Cheat ausgewählt ist, wartet GameCompReady vor dem Spielstart, bis es deine Anmeldung und die aktive Verbindung erkennt.

## Die Idee hinter GameCompReady

Wenn du am selben PC arbeitest und spielst, können die Programme für deine Matches geschlossen bleiben, bis du sie brauchst. Ein Profil startet die Programme, die du für die jeweilige Spielsitzung ausgewählt hast.

## Erste Schritte

1. Lade das ZIP von [GitHub Releases](https://github.com/ReAlNoMo/GameCompReady/releases) herunter, sobald ein Release verfügbar ist. Entpacke das vollständige Archiv und öffne `GameCompReady.exe` unter 64-Bit-Windows. Installiere Spiele und zugehörige Clients separat.
2. Wähle dein Spiel, den Sprachchat und deine Werkzeuge aus. Speichere die Auswahl als Profil. GameCompReady wählt bei Bedarf die zugehörige Spieleplattform mit aus.
3. Wähle für FACEIT mit CS2 **Counter-Strike 2**, **FACEIT** und **FACEIT Anti-Cheat**. Klicke auf **RUN**. Melde dich bei Bedarf im Anti-Cheat an. Sobald der Launcher die Verbindung erkennt, setzt er den Start fort. Den Fortschritt siehst du im **Startprotokoll**.

### Erster Start unter Windows

Die Codesignierung ist in Arbeit. Wenn dein ZIP vom offiziellen Projekt stammt und SmartScreen lediglich vor einer unbekannten App warnt, klicke auf **Weitere Informationen → Trotzdem ausführen**, sofern Windows die Option anbietet. Brich ab, wenn Windows Schadsoftware meldet oder dein Gerät den Start blockiert. [Microsoft-Anleitung zu SmartScreen](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/publish-first-app#step-6-handle-smartscreen-for-new-apps)

## Profil einrichten

- **Spiele:** Counter-Strike 2, PUBG: Battlegrounds, Apex Legends, Call of Duty, Overwatch 2, VALORANT, Rainbow Six Siege X und CrossFire. Die Anleitung nennt die [unterstützten Editionen und Anzeigeoptionen](Native/Full/Anleitung.md#spiele-und-anzeige).
- **Sprachchat:** Discord, Dorion, Vesktop, TeamSpeak 3 und TeamSpeak 6.
- **Windows-Werkzeuge:** Dual Monitor Tools kann den Mauszeiger per eingerichteter Tastenkombination auf deinem Hauptmonitor festsetzen. Intelligent Standby List Cleaner (ISLC) kann bei Rucklern helfen, die mit dem Standbyspeicher zusammenhängen. Ob es hilft, hängt von der Ursache ab.
- **Anzeige:** Übernimm auf Wunsch eine unterstützte Spielauflösung vor dem Start auf deinem Hauptmonitor. **Anzeige zurücksetzen** stellt den gesicherten Anzeigezustand wieder her.

## Spiele aktuell halten

Öffne den passenden Spieleclient vor deiner Sitzung. Wenn er im Hintergrund nach Updates suchen soll, kannst du ihn je nach Client mit Windows starten lassen. Ob er Patches automatisch lädt, hängt von seinen Einstellungen ab.

| Spieleclient | Spiele, die er aktualisiert |
| --- | --- |
| [Steam](https://help.steampowered.com/de/faqs/view/71AB-698D-57EB-178C) | CS2, PUBG, Apex Legends, Call of Duty, Overwatch 2 und Rainbow Six Siege X bei Steam-Installationen |
| [Riot Client](https://www.riotgames.com/en/news/riot-client-background-patching-valorant) | VALORANT |
| [Ubisoft Connect](https://www.ubisoft.com/de-de/help/connectivity-and-performance/article/changing-download-options-in-ubisoft-connect/000061161) | Rainbow Six Siege X bei Installationen über Ubisoft Connect |
| CrossFire-Launcher | CrossFire. Verwende den Launcher deiner regionalen Ausgabe. |

## GameCompReady aktualisieren

Sobald ein neues ZIP verfügbar ist, beende GameCompReady und entpacke das vollständige ZIP für ein manuelles Update. Deine Profile bleiben im Windows-Benutzerordner erhalten.

**Geplant:** Automatische Installation geprüfter Updates, sobald die Codesignierung und der öffentliche Release-Prozess bereit sind.

## Hilfe und Fehlermeldungen

Unter **Einstellungen → Diagnose → Fehler melden** öffnet sich das Meldeformular im Browser. Gib deine Version und die Schritte zum Nachstellen an. Füge nur die relevanten, geprüften Zeilen aus dem Startprotokoll ein. [Anleitung](Native/Full/Anleitung.md)
