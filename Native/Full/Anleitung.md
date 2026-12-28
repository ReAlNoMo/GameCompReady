# GameCompReady – Anleitung

[English](Guide.md)

GameCompReady ist für FACEIT und verschiedene kompetitive Spiele ausgelegt. Ein Profil verbindet dein Spiel mit dem Sprachchat und den Windows-Werkzeugen, die du für diese Sitzung nutzt.

## Spielsitzung starten

Der Launcher startet ausgewählte Programme und optional ein unterstütztes Spiel pro Profil. Die native `GameCompReady.exe` benötigt zur Laufzeit keine PowerShell-Skripte. Sie ist für 64-Bit-Windows vorgesehen, insbesondere Windows 11. Installiere Spiele, zugehörige Launcher und gewünschte Programme separat. Öffne GameCompReady ohne Administratorrechte. **RUN** startet keine ausgewählten Programme, wenn GameCompReady mit Administratorrechten läuft oder die eigenen Rechte nicht prüfen kann.

**Erster Start unter Windows.** Die aktuellen Builds sind unsigniert. Die Codesignierung ist für eine spätere Version geplant. Öffne nur ein vollständiges ZIP aus einer offiziellen Projektquelle oder direkt vom Maintainer. Warnt Microsoft Defender SmartScreen bei dieser geprüften Datei vor einer unbekannten App, wähle **Weitere Informationen → Trotzdem ausführen**, sofern Windows die Option anbietet. Brich ab, wenn Windows Schadsoftware meldet oder eine Geräterichtlinie den Start blockiert. [Microsoft-Anleitung zu SmartScreen](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/publish-first-app#step-6-handle-smartscreen-for-new-apps)

1. Starte `GameCompReady.exe`. Beim ersten Start sucht der Launcher nach installierten Programmen. Über **Installierte Programme suchen** kannst du die Suche später wiederholen.
2. Wähle ein Profil und hake die gewünschten Programme an. Du kannst Programme allein starten oder unter **Spiele** zusätzlich ein Spiel auswählen. Die Auswahl aktiviert die benötigten Plattformen, etwa Steam für CS2. In der Gruppe **FACEIT** stehen FACEIT und FACEIT Anti-Cheat als separate Einträge. Klappe **Nicht installiert** auf, um die bei der Suche nicht gefundenen Programme zu sehen. Die Suche kann Installationen übersehen. Starte sie nach einer Installation oder einem Standortwechsel des Programms erneut.
3. Die Schaltfläche **DE/EN** wechselt die Anzeigesprache. Fahre mit der Maus über ein Symbol, um seine Bedeutung zu sehen. Unter **Einstellungen** wählst du den Monitor, **Links** oder **Rechts** als Startposition, den Windows-Autostart und das Minimieren in Taskleiste oder Infobereich. Ist der ausgewählte Monitor nicht verfügbar, dient der Hauptmonitor als Fallback. **Mit Windows starten** öffnet GameCompReady bei der Anmeldung. Ein Profil startest du mit **RUN**.
4. **RUN** stellt vor dem Start der Programme den gewählten Wiedergabeausgang ein. Danach starten zuerst die ausgewählten FACEIT-Programme, dann Desktop-Werkzeuge, Sprachchat und benötigte Spielplattformen. Bereits laufende Programme werden berücksichtigt. Danach prüft der Launcher die Bereitschaft des ausgewählten Anti-Cheat, übernimmt bei Bedarf die gewählte Auflösung und die Spielfarben und startet das Spiel. Sind ein Spiel und FACEIT Anti-Cheat ausgewählt, wartet der Launcher bis zu 30 Sekunden auf den Anti-Cheat-Prozess und anschließend auf die erkennbaren Anzeigen „LOGOUT“ und „Connected“. „LOGIN WITH FACEIT“ hält den Start an. Öffne bei Bedarf das Anti-Cheat-Fenster und melde dich an. Sobald die Verbindung eindeutig erkannt wurde, setzt der Launcher den Start fort. Mit **Start abbrechen** stoppst du die weiteren Startschritte. GameCompReady versucht, die betroffenen Einstellungen wiederherzustellen. Ein unvollständiger Reset steht im Startprotokoll. Bereits offene und bei diesem Start geöffnete Programme laufen weiter. Für das CS2-Spielfenster wartet der Launcher bis zu 180 Sekunden. Bei anderen Spielen prüft er, ob der Spielprozess erscheint. Im Startprotokoll siehst du, welche Programme gestartet wurden, welche bereits liefen und bei welchen Schritten Handlungsbedarf besteht.

**Hauptfenster bedienen.** In **Programme**, **Originaleinstellungen** und **Startprotokoll** kannst du jeweils scrollen, wenn der Inhalt nicht in den Kasten passt. Ziehe am oberen oder unteren Fensterrand, um die Höhe anzupassen. Über **Informationen** findest du die unterstützten Spiele und Programme, empfohlene Werkzeuge, den Herausgeber und den Link zum offiziellen GitHub-Repository.

## Nach dem Spielstart

Unter **Einstellungen** kann **Nach erfolgreichem Start beenden** aktiviert werden. Bei Startfehlern bleibt das Fenster zur Prüfung offen. Ist das automatische Beenden aus, minimiert sich GameCompReady nach einem erfolgreichen Spielstart. Mit **Im Infobereich minimieren** landet das Symbol im Infobereich der Taskleiste. Ein Klick öffnet den Launcher wieder. Im Rechtsklickmenü stehen auch **Launcher öffnen** und **Beenden** zur Auswahl. Nach einem bestätigten Start versucht GameCompReady, die Windows-Prozesspriorität des neu gestarteten Spiels auf **Hoch** zu setzen. GameCompReady prüft denselben Spielprozess 45 und 75 Sekunden nach der Startbestätigung erneut und stellt **Hoch** bei niedrigerer Priorität wieder her, sofern Windows die Änderung zulässt. Das Startprotokoll erfasst beide Prüfungen und meldet Fehler. Bei CS2 prüft der Launcher zusätzlich bei jeder Rückkehr ins Spielfenster, solange er läuft. Der Windows-Spielmodus kann bei einem Wechsel in den Hintergrund die Priorität wieder ändern. Ist das automatische Beenden aktiv, bleibt GameCompReady bei CS2 bis zum Spielende minimiert, bei anderen Spielen bis zum Abschluss der beiden Nachprüfungen.

## Audioausgang auswählen

Unter **Originaleinstellungen → Benutzerdefinierte Spielaudioausgabe** steht in Fettschrift der Windows-Multimediaausgang, der vor dem ersten Wechsel gesichert wurde. Solange keine Sicherung vorliegt, steht dort der aktuelle Windows-Standard für Multimedia. Scrolle bei Bedarf innerhalb der **Originaleinstellungen** bis zum Audiokasten.

Klappe unterhalb des ursprünglichen Ausgangs **Audioausgang fürs Spielen wählen:** auf und wähle einen aktiven Windows-Wiedergabeausgang für das Profil, zum Beispiel deinen Kopfhörer. Der ausgewählte Ausgang ist in der aufgeklappten Liste markiert. **Windows-Standard beibehalten** lässt die aktuelle Audioausgabe bestehen. Speichere das Profil, um die Auswahl zu behalten. Mit **RUN** wird sie gespeichert und der Ausgang vor dem Start der Programme gewechselt.

GameCompReady setzt den Windows-Standard für die drei Wiedergaberollen Konsole, Multimedia und Kommunikation. Mit **Originaleinstellungen wiederherstellen** oder **GCR Restore Original Settings** stellst du für jede Rolle das gesicherte Gerät wieder her. Fehlt ein ursprüngliches Gerät, bleibt die Sicherung erhalten. Verbinde das Gerät wieder und wiederhole den Reset. Apps mit einem fest eingestellten Ausgang können weiterhin dieses Gerät verwenden. Mikrofon, Lautstärke und Stummschaltung bleiben wie eingestellt. Ist der im Profil ausgewählte Ausgang nicht verfügbar, stoppt der Start. Verbinde ihn wieder oder wähle vor **RUN** einen anderen Ausgang. Die Auswahl gilt für diesen PC und wird beim Profilexport ausgelassen.

## Auflösung übernehmen und Anzeige zurücksetzen

Nutze nach der Spielsitzung **Originaleinstellungen wiederherstellen** oder die passende Desktop-Verknüpfung. Wenn du das Spiel beendest oder den Launcher schließt, bleiben die Einstellungen der Sitzung aktiv.

Unter **Originaleinstellungen** steht unter der ursprünglichen Auflösung die Grafikkarte, mit der der Windows-Hauptmonitor verbunden ist.

Wähle unter **Spiele** ein Spiel aus. Unter **Benutzerdefinierte Spielauflösung** erscheint nur dieses Spiel. Aktiviere das Kontrollkästchen, wenn die Auflösung übernommen werden soll. Vor dem Spielstart versucht der Launcher, den Windows-Hauptmonitor auf die ermittelte Auflösung und eine unterstützte Bildwiederholrate umzustellen. Wenn Spiel und Desktop bereits dieselbe Auflösung verwenden, entfällt beim Wechsel zwischen Spiel und Desktop ein zusätzlicher Auflösungswechsel. Das kann den Wechsel beschleunigen. Die vorherige Anzeige und Desktop-Symbolpositionen werden gesichert. Ist die ursprüngliche Monitorkonfiguration bereits vollständig wiederhergestellt, kann der Launcher eine alte Sicherung archivieren und die aktuellen Symbolpositionen für den nächsten Start sichern. Fenster auf Nebenmonitoren werden nach einem Wechsel nach Möglichkeit zurückversetzt. Minimierte und maximierte Fenster bleiben dabei ausgespart. Mit **Originaleinstellungen wiederherstellen** setzt du die Anzeige auf die gesicherten Werte zurück. Der Desktoplink-Button legt **GCR** zum Öffnen des Launchers und **GCR Restore Original Settings** zur Wiederherstellung von Anzeige, Desktop-Symbolpositionen, Spielfarben und Wiedergabe an. Bei einem Namenskonflikt verwendet er einen freien Namen. Der Launcher versucht, die Links auf dem Hauptmonitor zu platzieren und meldet, falls Explorer dies nicht bestätigen kann.

Bei unklarer Spielkonfiguration, nicht unterstütztem Modus, automatisch angeordneten Desktop-Symbolen oder einer veränderten Monitorkonfiguration kann der Anzeigewechsel beziehungsweise Reset verweigert werden. Weichen die Desktop-Einträge von der Sicherung ab, aktualisiert GameCompReady die Explorer-Ansicht einmal und vergleicht sie im selben Reset erneut. Symbolpositionen werden nur wiederhergestellt, wenn die Einträge vollständig übereinstimmen. Beachte die Statusmeldung und bewahre vorhandene Sicherungsdateien bei einem Fehler auf. Stelle ältere PowerShell-Anzeigesicherungen mit der bisherigen PowerShell-Variante wieder her.

## Profile speichern und sichern

Gib einen Namen ein und klicke auf das Symbol zum Erstellen, um die aktuelle Auswahl und die Einstellungen als neues Profil zu speichern. Mit dem Speichern-Symbol aktualisierst du das ausgewählte Profil ohne Spielstart. Das Löschsymbol fragt nach einer Bestätigung. Mindestens ein Profil bleibt erhalten.

Bei ungespeicherten Profiländerungen ist das Speichern-Symbol hervorgehoben. Beim Schließen oder Wechseln des Profils kannst du **Speichern**, **Verwerfen** oder **Abbrechen** wählen. **RUN** speichert das aktive Profil vor dem Start. Schlägt das Speichern fehl, bleiben die Änderungen im Launcher erhalten. **Esc** und das X im Dialog entsprechen **Abbrechen**.

Unter **Einstellungen → Profile → Alle Profile exportieren** erstellst du eine JSON-Kopie deiner Profile einschließlich der aktuellen Änderungen. Die Datei enthält die Programmauswahl, die Optionen für die Spielauflösung und die gespeicherten Spielfarben. Gerätespezifische Wiedergabeausgänge, erkannte Windows-Pfade und allgemeine Launcher-Einstellungen bleiben auf dem ursprünglichen PC. **Profile importieren** fügt Profile aus dieser Datei hinzu. Bereits vorhandene Namen erhalten beim Import einen nummerierten Zusatz.

## Eigene Spielfarben

Wähle unter **Spiele** ein Spiel aus und klappe seine Zeile unter **Originaleinstellungen → Benutzerdefinierte Spielfarben** auf. Passe die verfügbaren Farbregler über die Schieberegler oder Zahlenfelder an. Setze das Häkchen beim Spiel, um die Werte beim nächsten Start anzuwenden. Klicke vor dem Profilwechsel oder Schließen des Launchers auf **Profil speichern**, damit die Änderungen erhalten bleiben. **RUN** speichert das aktuelle Profil ebenfalls vor dem Start.

Benutzerdefinierte Spielfarben benötigen **AMD Software: Adrenalin Edition** oder einen **NVIDIA-Grafiktreiber** für die Grafikkarte, an der der Windows-Hauptmonitor angeschlossen ist. Bei AMD stehen Farbtemperatur, Helligkeit, Farbton, Kontrast und Sättigung zur Verfügung. Adrenalin kann geschlossen bleiben und sein Schalter **Custom Color** behält seine Einstellung.

Die NVIDIA-Unterstützung ist experimentell. Je nach Treiber stehen **Digital Vibrance** und **Farbton** zur Verfügung. Die NVIDIA-Systemsteuerung kann geschlossen bleiben. Diese Regler nutzen undokumentierte NVAPI-Funktionen. Ihre Verfügbarkeit hängt vom Treiber und der Anzeige ab. NVIDIA benötigt einen eindeutig zugeordneten Hauptmonitor und deaktiviertes Windows Advanced Color einschließlich HDR. GameCompReady speichert AMD- und NVIDIA-Profilwerte getrennt. **(nicht unterstützt)** bedeutet, dass GameCompReady die Software, den Treiber oder den Monitor nicht eindeutig prüfen konnte. [NVIDIA-Systemsteuerung](https://www.nvidia.com/content/Control-Panel-Help/vLatest/en-us/mergedProjects/Display/CS_Adjust_Color_Settings_Advanced.htm) · [NVIDIA NVAPI SDK](https://github.com/NVIDIA/nvapi) · [NVAPIWrapper-Implementierung](https://github.com/falahati/NvAPIWrapper/blob/master/NvAPIWrapper/Native/DisplayApi.cs)

Vor der ersten Änderung sichert GameCompReady die Desktop-Farbwerte und den Modus der Farbtemperatur. Mit **RUN** kannst du auf demselben unterstützten Monitor erneut Farben übernehmen, auch wenn das ausgewählte Spiel bereits läuft. Die ursprüngliche Sicherung bleibt für **Originaleinstellungen wiederherstellen** oder **GCR Restore Original Settings** erhalten. Lass für den Reset den ursprünglichen Monitor angeschlossen. Beim Wiederherstellen einer älteren Sicherung kann Adrenalin kurz erscheinen, um den gespeicherten Schalter **Custom Color** zurückzusetzen. Scheitert der Reset, bleibt die Sicherung erhalten.

Die öffentliche NVIDIA-Schnittstelle für Ausgabefarben steuert Signaleinstellungen wie Farbformat und Farbtiefe. Helligkeit, Kontrast, Gamma und Farbtemperatur bleiben bei NVIDIA in GameCompReady ausgeblendet, weil der Launcher die entsprechenden Werte der NVIDIA-Systemsteuerung nicht zuverlässig wiederherstellen kann. [NVIDIA SDK-Referenz](https://docs.nvidia.com/nvapi/group__dispcontrol.html) · [Microsoft-Dokumentation zur Gamma-Rampe](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-setdevicegammaramp)

### NVIDIA-Spielfarben testen

**Der Livetest auf NVIDIA-Hardware steht noch aus.** Automatisierte Tests prüfen das Sichern und Zurücksetzen mit einem simulierten NVIDIA-Treiber. Die folgenden Schritte prüfen die sichtbare Wirkung und die Wiederherstellung auf einem echten NVIDIA-System.

1. Notiere Digital Vibrance und Farbton aus der NVIDIA-Systemsteuerung. Lass während des Tests denselben Hauptmonitor angeschlossen.
2. Klappe in GameCompReady ein installiertes Spiel auf. Ändere einen verfügbaren Regler so weit, dass der Unterschied sichtbar sein sollte, setze das Häkchen und klicke auf **RUN**.
3. Prüfe, ob sich die Farben am Hauptmonitor ändern. Klicke nach dem Test auf **Originaleinstellungen wiederherstellen** und vergleiche die Werte und das Bild mit dem Ausgangszustand.
4. Falls ein Regler fehlt oder der Reset fehlschlägt, gib NVIDIA-Modell, Treiberversion, Monitoranschluss, HDR-Status und den relevanten Ausschnitt aus dem Startprotokoll an.

## Diagnose und Fehlermeldungen

Unter **Einstellungen → Diagnose → Diagnose exportieren** speicherst du einen lokalen JSON-Bericht. Er kann unter anderem Windows- und Treiberversionen, Hardware, Anzeigeanordnung, den Status von Windows-Sicherheitsfunktionen, die Programmauswahl und Fehlercodes enthalten. Unter `events` und gegebenenfalls `persistentEvents` stehen Start- und Fehlerereignisse.

Über **Einstellungen → Diagnose → Fehler melden** öffnet ein Klick die in den Einstellungen angezeigte Adresse im Standardbrowser. Melde dich zum Absenden auf GitHub an. Füge nur geprüfte, für den Fehler relevante Zeilen aus dem Startprotokoll oder dem JSON-Bericht ein. Entferne persönliche Daten aus dem Auszug. Die vollständige JSON-Datei bleibt auf deinem PC.

Melde vermutete Sicherheitslücken vertraulich über das Formular in der [Sicherheitsrichtlinie](https://github.com/ReAlNoMo/GameCompReady/security/policy). Das Issue-Formular ist für gewöhnliche Fehlermeldungen gedacht.

## Profile und lokale Dateien

Profile und native Einstellungen liegen unter `%LOCALAPPDATA%\CS2-Initializer\NativeGuiSettings.json`; die vorhandene PowerShell-Datei `GuiSettings.json` wird bei fehlenden nativen Einstellungen als Ausgangspunkt eingelesen und nicht überschrieben. Anzeige- und Wiedergabesicherungen sowie lokale Ereignisse liegen ebenfalls in diesem Benutzerordner. Die EXE kann aus einem beliebigen entpackten Ordner gestartet werden. Aktualisiere die Desktop- und Autostart-Verknüpfungen, wenn du den Ordner verschiebst. GameCompReady und der alte CS2 Launcher verwenden denselben lokalen Datenordner und können nicht gleichzeitig laufen. Entferne den Autostart-Link des alten Launchers, bevor du den Autostart für GameCompReady aktivierst.

## GameCompReady aktualisieren

Beende GameCompReady. Verwende das vollständige ZIP von [GitHub Releases](https://github.com/ReAlNoMo/GameCompReady/releases). Du kannst es auch in einen neuen Ordner entpacken und deine Verknüpfungen darauf umstellen. Profile und Einstellungen bleiben im Windows-Benutzerordner erhalten.

**Updates in der App sind vorübergehend deaktiviert.** Die geplante Updatesuche vergleicht die installierte Version mit dem neuesten öffentlichen GitHub-Release. Die Installation eines EXE-Updates setzt eine gültige Codesignatur und ein passendes hinterlegtes Herausgeberzertifikat voraus.

## Spiele und Anzeige

| Spiel | Plattform oder Startvoraussetzung | Erkennung der Spielanzeige |
| --- | --- | --- |
| Counter-Strike 2 | Steam | Auflösung aus der Steam-Kontokonfiguration. Übernahme möglich. |
| PUBG: Battlegrounds | Steam | Auflösung. Übernahme nur bei erkanntem Vollbildmodus. |
| Apex Legends | Steam | Auflösung. Übernahme nur bei erkanntem Vollbildmodus ohne Randlos-Option. |
| Call of Duty | Steam | Keine Auflösungserkennung. |
| Overwatch 2 | Steam | Auflösung, falls lesbar. Keine Übernahme. |
| VALORANT | Riot Client | Auflösung. Übernahme nur bei eindeutiger Konfiguration und erkanntem Vollbildmodus. |
| Rainbow Six Siege X | Steam und Ubisoft Connect für die Steam-Ausgabe. Ubisoft Connect für die eigenständige Ausgabe mit registriertem Produkt **635**. | Auflösung bei eindeutiger Konfiguration. Keine Übernahme. |
| CrossFire | Regionsabhängig. Erwartet `CF_G4box.exe` bei der erkannten Installation. | Keine Auflösungserkennung. |

GameCompReady lädt den zuletzt erkannten Pfad beim Start erneut. Für die eigenständige Siege-Ausgabe muss er auf dieselbe Datei zeigen wie die aktuelle Windows-Registrierung des Ubisoft-Produkts **635**. Wurde ein Spiel verschoben oder neu installiert, nutze **Installierte Programme suchen**. Andere Editionen, Installationsvarianten und der vollständige Spielstart auf weiteren Systemen sind nur teilweise geprüft.

Die Liste zeigt die Spielauflösung ohne Hz-Angabe. **(nicht unterstützt)** bedeutet, dass Windows auf dem aktuellen Hauptmonitor keinen passenden Modus bestätigt. Das Kästchen ist dann gesperrt. Beim Umschalten nutzt GameCompReady intern die gespeicherte Frequenz, sofern Windows sie bestätigt, sonst einen geprüften Alternativmodus.

## Windows-Werkzeuge

Unter **Info → Empfohlene Werkzeuge** findest du Kurzbeschreibungen zu Dual Monitor Tools und ISLC. In DMT kannst du eine Tastenkombination einrichten, die den Mauszeiger beim Öffnen des CS2-Menüs mit Esc auf dem Hauptmonitor festsetzt. So kann er den Hauptmonitor nicht verlassen und ein versehentlicher Klick auf einen anderen Monitor kann dich nicht aus dem Spiel holen. ISLC überwacht den Windows-Standbycache und kann ihn nach eingestellten Grenzwerten oder manuell leeren. Bei speicherbedingten Rucklern kann das helfen. Eine benutzerdefinierte Timerauflösung ist in ISLC optional. [DMT-Cursor-Dokumentation](https://dualmonitortool.sourceforge.net/dmt_cursor.html) · [ISLC-Funktionen](https://www.wagnardsoft.com/forums/viewtopic.php?t=1256)

## Spieleicons

Die Programmliste verwendet eigene Kategoriesymbole. Das Spielfenster steht für Spielplattformen und FACEIT, das Gamepad für Spiele, die Kacheln für Desktop-Werkzeuge und die Sprechblase für Sprachchat. Das Gamepad erscheint auch bei der Spielauflösung. Die Pakete enthalten diese Symbole direkt im Programm.
