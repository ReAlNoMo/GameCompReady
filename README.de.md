<h1>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="Assets/Heading-Dark.png">
    <source media="(prefers-color-scheme: light)" srcset="Assets/Heading-Light.png">
    <img alt="GameCompReady" src="Assets/Heading-Light.png" width="270">
  </picture>
</h1>

**Ein Windows-Launcher für Competitive Gaming mit Fokus auf FACEIT und kompetitive Spiele.**

[English](README.md) · [Anleitung](Native/Full/Anleitung.md) · [Fehler melden](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml)

Wähle ein Profil und klicke auf **RUN**. GameCompReady startet das Spiel, den Sprachchat und die Windows-Werkzeuge, die du für diese Sitzung ausgewählt hast. Lege dir ein FACEIT-Profil für deine Matches und eigene Profile für deine anderen kompetitiven Spiele an.

## 💡 Die Idee hinter GameCompReady

Wenn du am selben PC arbeitest und spielst, brauchst du die Programme für deine Matches erst, wenn du spielen willst. Lass diese Programme aus dem Windows-Autostart. So muss Windows bei der Anmeldung weniger gleichzeitig laden und die Programme bleiben geschlossen, bis du sie brauchst.

- **Mit einem Klick für die Spielsitzung bereit.** Sobald dein Profil eingerichtet ist, klickst du auf **RUN**. Während deine Clients, der Sprachchat und das Spiel starten, kannst du dir etwas zu trinken oder einen Snack holen. Falls FACEIT Anti-Cheat eine Anmeldung verlangt, melde dich zuerst an. GameCompReady wartet auf die Verbindung und setzt den Start danach fort.
- **Ein schlanker Launcher.** GameCompReady läuft als native Windows-App. Nach dem Start kann sich der Launcher in die Taskleiste oder den Infobereich minimieren oder sich nach seinen Nachprüfungen beenden. Spiel, Sprachchat und Werkzeuge können eigenständig weiterlaufen.
- **Flüssiger zwischen Spiel und Desktop wechseln.** Wenn du mit einer anderen Auflösung spielst, kann GameCompReady den Windows-Hauptmonitor vor dem Start auf diese Auflösung einstellen, sofern Windows den Modus unterstützt. Stimmen Spiel- und Desktop-Auflösung überein, entfällt beim Wechsel ein zusätzlicher Auflösungswechsel. Mit **Originaleinstellungen wiederherstellen** stellst du die gesicherte Anzeige, die Desktop-Farben und den Windows-Audioausgang wieder her. Unter **Originaleinstellungen → Benutzerdefinierte Spielaudioausgabe** steht der ursprüngliche Windows-Wiedergabeausgang in Fettschrift. Über **Audioausgang fürs Spielen wählen:** klappst du die Optionen für die Spielsitzung auf. [Audioausgang wählen und wiederherstellen](Native/Full/Anleitung.md#audioausgang-auswählen)

## 🚀 Erste Schritte

1. **GameCompReady öffnen.** Lade das ZIP von [GitHub Releases](https://github.com/ReAlNoMo/GameCompReady/releases) herunter. Entpacke das vollständige Archiv und öffne `GameCompReady.exe` unter 64-Bit-Windows ohne Administratorrechte. Installiere Spiele und zugehörige Clients separat.
2. **Ein Profil speichern.** Wähle unter **Spiele** ein Spiel sowie den Sprachchat und die Werkzeuge für die Sitzung. Die Kästen **Benutzerdefinierte Spielauflösung** und **Benutzerdefinierte Spielfarben** zeigen das ausgewählte Spiel. GameCompReady wählt bei Bedarf die zugehörige Spieleplattform mit aus. Speichere das Profil für deine nächsten Sitzungen.
3. **Die Spielsitzung starten.** Wähle dein Profil und klicke auf **RUN**. Nimm für eine FACEIT-Sitzung **FACEIT** und **FACEIT Anti-Cheat** ins Profil auf. Melde dich bei Bedarf im Anti-Cheat an. Im **Startprotokoll** siehst du, was bereits läuft und wo deine Hilfe gefragt ist. Mit **Start abbrechen** stoppst du die übrigen Schritte. GameCompReady versucht, die betroffenen Einstellungen wiederherzustellen.

### 💾 Profile speichern und sichern

Bei ungespeicherten Profiländerungen ist das Speichern-Symbol hervorgehoben. Beim Schließen oder Profilwechsel kannst du **Speichern**, **Verwerfen** oder **Abbrechen** wählen. **RUN** speichert das aktive Profil vor dem Start.

Unter **Einstellungen → Profile** erstellst du mit **Alle Profile exportieren** eine JSON-Sicherung. Mit **Profile importieren** fügst du Profile aus einer Sicherung hinzu. Vorhandene Profile bleiben erhalten. Bei gleichen Namen erhalten die importierten Profile einen nummerierten Zusatz. Mehr dazu in der [Anleitung zur Profilsicherung](Native/Full/Anleitung.md#profile-speichern-und-sichern).

### 🛡️ Erster Start unter Windows

Die aktuellen Builds sind unsigniert. Die Codesignierung ist für eine spätere Version geplant. Öffne nur ein vollständiges ZIP aus einer offiziellen Projektquelle oder direkt vom Maintainer. Warnt Microsoft Defender SmartScreen bei dieser geprüften Datei vor einer unbekannten App, wähle **Weitere Informationen → Trotzdem ausführen**, sofern Windows die Option anbietet. Brich ab, wenn Windows Schadsoftware meldet oder eine Geräterichtlinie den Start blockiert. [Microsoft-Anleitung zu SmartScreen](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/publish-first-app#step-6-handle-smartscreen-for-new-apps)

## 🖼️ Oberfläche und Startprotokoll

**GameCompReady vor einer Spielsitzung.** Das FACEIT-Profil bündelt Spiel, Sprachchat, Windows-Werkzeuge und die optionale Spielauflösung.

<img src="Assets/Screenshots/gamecompready-interface.png" width="560" alt="GameCompReady-Hauptfenster mit ausgewähltem FACEIT-Profil, Programmen und Spielauflösung">

**Ein erfolgreicher Start mit FACEIT.** Das vollständige Protokoll zeigt die Bereitschaft von FACEIT Anti-Cheat, die Anpassung von Anzeige und Farben, den CS2-Start und die Prioritätsprüfungen. Die letzten Einträge zeigen, dass Windows-Audio und Spielfarben zurückgesetzt wurden.

<img src="Assets/Screenshots/gamecompready-faceit-launch-log.png" width="560" alt="Vollständiges GameCompReady-Protokoll mit erfolgreichem FACEIT- und CS2-Start, Prioritätsprüfungen und Wiederherstellung">

## 🎮 Was in dein Profil passt

Ein Profil kann die verfügbaren Programme aus der folgenden Liste in beliebiger Kombination starten. Dazu kannst du höchstens ein Spiel auswählen.

- **🎯 Spiele.** Wähle Counter-Strike 2, PUBG: Battlegrounds, Apex Legends, Call of Duty, Overwatch 2, VALORANT, Rainbow Six Siege X oder CrossFire. [Unterstützte Editionen und Anzeigeoptionen](Native/Full/Anleitung.md#spiele-und-anzeige)
- **Plattformen.** Wähle Steam, Riot Client oder Ubisoft Connect. Wenn ein Spiel eine Plattform benötigt, wählt GameCompReady sie automatisch aus. Die Steam-Ausgabe von Rainbow Six Siege X braucht Steam und Ubisoft Connect.
- **FACEIT.** Füge FACEIT und FACEIT Anti-Cheat als separate Einträge hinzu. Wenn du Anti-Cheat zusammen mit einem Spiel auswählst, wartet GameCompReady vor dem Spielstart auf die bestätigte Verbindung.
- **💬 Sprachchat.** Starte Discord, TeamSpeak 3 oder TeamSpeak 6 zusammen mit deinem Spiel. Dorion und Vesktop findest du unter **Sprachchat - Alternativen**.
- **🛠️ Windows-Werkzeuge.** Mit einer in **Dual Monitor Tools** eingerichteten Tastenkombination kannst du den Mauszeiger auf deinem Hauptmonitor festsetzen. So holt dich ein versehentlicher Klick auf den zweiten Monitor nicht aus dem Spiel. **Intelligent Standby List Cleaner (ISLC)** kann den Windows-Standbycache leeren und bei Rucklern helfen, die mit dem Standbyspeicher zusammenhängen.
- **Benutzerdefinierte Spielauflösung.** Übernimm die erkannte Auflösung des ausgewählten Spiels auf den Windows-Hauptmonitor, wenn Spiel und Anzeigemodus das zulassen. [Auflösung übernehmen und zurücksetzen](Native/Full/Anleitung.md#auflösung-übernehmen-und-anzeige-zurücksetzen)
- **Benutzerdefinierte Spielfarben.** Speichere und aktiviere die Farbwerte für das ausgewählte Spiel am Hauptmonitor. Die verfügbaren Regler hängen vom Grafiktreiber ab. [Spielfarben einstellen und zurücksetzen](Native/Full/Anleitung.md#eigene-spielfarben)
- **Benutzerdefinierte Spielaudioausgabe.** Wähle einen Windows-Wiedergabeausgang, etwa deinen Kopfhörer, oder behalte den aktuellen Windows-Standard. Die Auswahl gilt für diesen PC und bleibt beim Profilexport außen vor. [Audioausgang wählen und wiederherstellen](Native/Full/Anleitung.md#audioausgang-auswählen)

### Ausstehende Live-Tests

GameCompReady führt diese Spiele und Clients im Katalog. Ob der Start über GameCompReady klappt, ist für diese Einträge noch nicht an einer realen Installation geprüft.

- Apex Legends (Steam erforderlich)
- Call of Duty (Steam erforderlich)
- CrossFire
- Overwatch 2 (Steam erforderlich)
- PUBG: Battlegrounds (Steam erforderlich)
- Rainbow Six Siege X (Steam und Ubisoft Connect für die Steam-Ausgabe, Ubisoft Connect für die unterstützte eigenständige Ausgabe)
- Riot Client
- Ubisoft Connect
- VALORANT (Riot Client erforderlich)

## 🎨 Benutzerdefinierte Spielfarben

Unter **Originaleinstellungen → Benutzerdefinierte Spielfarben** legst du die Farbwerte für das unter **Spiele** ausgewählte Spiel fest. GameCompReady wendet sie vor dem Spielstart am Windows-Hauptmonitor an. **Originaleinstellungen wiederherstellen** stellt die gespeicherten Desktop-Farben wieder her.

- **AMD Adrenalin Edition** unterstützt Farbtemperatur, Helligkeit, Farbton, Kontrast und Sättigung.
- **NVIDIA-Grafiktreiber (experimentell)** können **Digital Vibrance** und **Farbton** am Hauptmonitor bereitstellen. HDR und Windows Advanced Color müssen dafür ausgeschaltet sein. **Der Livetest auf NVIDIA-Hardware steht noch aus.** Er soll die sichtbare Wirkung und die Wiederherstellung der Ausgangswerte prüfen. [NVIDIA-Testschritte](Native/Full/Anleitung.md#nvidia-spielfarben-testen)

## 📥 Empfehlung: Spiele vor der Sitzung aktualisieren

Öffne den Spieleclient etwas früher, damit er verfügbare Patches laden kann, bevor dein Team bereit ist. Wenn dein Client Hintergrundupdates unterstützt, lass ihn offen oder starte ihn mit Windows. Ob er Patches automatisch lädt, hängt von seinen Einstellungen ab.

- **[Steam](https://help.steampowered.com/de/faqs/view/71AB-698D-57EB-178C)** aktualisiert deine Steam-Installationen von CS2, PUBG, Apex Legends, Call of Duty, Overwatch 2 und Rainbow Six Siege X.
- **[Riot Client](https://www.riotgames.com/en/news/riot-client-background-patching-valorant)** aktualisiert VALORANT.
- **[Ubisoft Connect](https://www.ubisoft.com/de-de/help/connectivity-and-performance/article/changing-download-options-in-ubisoft-connect/000061161)** aktualisiert die über Ubisoft Connect verwalteten Installationen von Rainbow Six Siege X.
- **CrossFire-Launcher.** Prüfe mit dem Launcher deiner regionalen Ausgabe auf CrossFire-Updates.

## 🔄 GameCompReady aktualisieren

Sobald ein neues ZIP verfügbar ist, beende GameCompReady und entpacke das vollständige ZIP für ein manuelles Update. Deine Profile bleiben im Windows-Benutzerordner erhalten.

**Updates in der App sind vorübergehend deaktiviert.** Die Updatesuche und die automatische Installation werden freigegeben, sobald der signierte Release-Prozess bereit ist.

## 🐛 Hilfe und Fehlermeldungen

Unter **Einstellungen → Diagnose → Fehler melden** öffnet sich das Meldeformular im Browser. Gib deine Version und die Schritte zum Nachstellen an. Füge nur die relevanten, geprüften Zeilen aus dem Startprotokoll ein. [Anleitung](Native/Full/Anleitung.md)

Für vermutete Sicherheitslücken findest du den vertraulichen Meldeweg in der [Sicherheitsrichtlinie](SECURITY.md#deutsch).

## Entwicklung und KI-Unterstützung

ReAlNoMo betreut GameCompReady und entscheidet über Veröffentlichungen. OpenAI Codex übernimmt einen wesentlichen Teil der Programmierarbeit und unterstützt bei der Dokumentation und den automatisierten Tests.
