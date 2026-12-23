# GameCompReady UI Style Guide

Dieser Leitfaden gilt für neue und überarbeitete Oberflächen im gesamten Projekt. Das native Hauptfenster ist die visuelle Referenz. Änderungen an gemeinsamen Gestaltungsregeln hier dokumentieren und alle betroffenen Ansichten konsistent anpassen.

## Farben

| Verwendung | Farbe |
|---|---|
| Fensterhintergrund | `#111316` (RGB 17, 19, 22) |
| Karten und Bereiche | `#1E2126` (30, 33, 38) |
| Hervorgehobene Auflösungskarte | `#232220` (35, 34, 32) |
| Eingabefelder | `#111316` (17, 19, 22) |
| Schaltflächen | `#272C34` (39, 44, 52) |
| Standardrahmen / Kartenrahmen | `#353A42` / `#414852` |
| Primärakzent, Überschriften, Hover | `#FF9F45` (255, 159, 69) |
| Abschnittsüberschriften | `#FFBE7D` (255, 190, 125) |
| Ausgewählter Rahmen | `#BB6722` (187, 103, 34) |
| Primärtext | `#EBEDF0` (235, 237, 240) |
| Sekundärtext | `#A5AFB9` (165, 175, 185) |
| Löschen / Fehler | `#F06464` (240, 100, 100) |

Status zusätzlich mit Text oder Symbol kennzeichnen. Ausreichenden Kontrast für normalen, ausgewählten und deaktivierten Zustand prüfen.

## Typografie und Aufbau

- Segoe UI; Basis 14, Abschnitte 14 Semibold, Hauptüberschriften 16 Bold, Werte 21 Bold, Produkttitel 28 Bold. Angaben sind logische Pixel bei 96 DPI.
- Hauptüberschriften orange und deutlich; Gruppenüberschriften heller orange. Hilfetexte zurückhaltend, aber lesbar.
- Verwandte Inhalte in dunklen Karten mit feinem Rahmen und abgerundeten Ecken gruppieren; konsistente Abstände und Ausrichtung wie im Hauptfenster verwenden.
- Deutsch und Englisch vollständig pflegen; Bezeichnungen, Fehlermeldungen, Tooltips und Dialoge bei Sprachwechsel aktualisieren. Texte dürfen nicht abgeschnitten werden.

## Formen, Schaltflächen und Symbole

- Karten, Dialogkarten, Eingaben, Dropdowns, Programmzeilen und Schaltflächen haben einheitlich abgerundete Ecken. Die GDI-Referenz verwendet `RoundRect` mit 6–8 logischen Pixeln Ellipsendurchmesser; die Größe wird mit der Monitor-DPI skaliert. Kleine Elemente erhalten eine entsprechend kleinere Rundung. Keine unvermittelten eckigen Sonderformen.
- Standardbuttons: Grund `#272C34`, Rahmen `#414852`, helle Beschriftung. Hover: orangener Rahmen und gegebenenfalls oranges Icon; gedrückt: `#3C424B`. Fokus bleibt zusätzlich sichtbar. Deaktivierte Elemente kontrastreich abschwächen.
- Primäre Aktionen erhalten den orangefarbenen Akzent; destruktive Aktionen nutzen den roten Akzent. Gleiche Aktionen behalten dasselbe Symbol und dieselbe Bedeutung in allen Fenstern.
- Neue Aktionssymbole als skalierbare Projektgrafik gestalten. Strichstärke, Rundungen, optische Zentrierung und Größe an den übrigen Aktionen ausrichten. Bei 96 DPI und höherer Skalierung müssen die Symbole im Normal-, Hover-, Fokus- und deaktivierten Zustand erkennbar bleiben.
- Programme mit eigenen Kategoriesymbolen in 16 logischen Pixeln darstellen. Spielfenster für Spielplattformen und FACEIT, Gamepad für Spiele, vier Kacheln für Desktop-Werkzeuge und Sprechblase für Sprachchat. Helle Konturen und ein orangefarbener Akzent verbinden die Varianten. Bei deaktivierten Zeilen beide Farben abtönen.
- Abhängigkeiten und Status als lesbarer Text; lange App-Namen dürfen innerhalb ihrer Zeile umbrechen. Sprachauswahl, Tooltips und zugängliche Namen werden lokalisiert.

## Bedienelemente und Interaktion

- Dunkle Eingabefelder und Dropdowns, dezente Rahmen; bei Hover oder Fokus orange hervorheben. Auswahl und Tastaturfokus klar erkennbar halten.
- Kontrollkästchen im Projektdesign: dunkler Grund, orange markierter Haken. Deaktivierte Elemente erkennbar abschwächen.
- Icon-Schaltflächen erhalten verständliche lokalisierte Tooltips, sichtbaren Hover- und Tastaturfokus sowie ausreichende Klickflächen. Löschen erhält die rote Akzentfarbe; primäre Aktionen nutzen Orange.
- Launcher-Aktionen, Pfeile und Haken als eigene Vektorsymbole zeichnen. Das Markenzeichen aus Play-Dreieck und vier Eckmarken dient für RUN und als Launcher-Icon. Die Monitorauswahl zeigt nummerierte Bildschirme in der erkannten Anordnung. Eine Markierung innerhalb eines kleinen Fensters zeigt die jeweilige Startecke. Auswahl und Fokus bleiben auch bei 96 DPI klar erkennbar.
- Flackern vermeiden: nur betroffene Bereiche ohne unnötiges Hintergrundlöschen neu zeichnen; Bedienelemente beim bloßen Zustandswechsel wiederverwenden. Vorhandene Animationen und Profile nicht beeinträchtigen.
- Bei Sprach- und Profilwechseln unveränderte Bedienelemente und Geometrie beibehalten. Den Hintergrund des Hauptfensters zusammen mit Rahmen und Karten zeichnen. Beim Scrollen eines Dialogs Positionsänderungen gemeinsam übernehmen, bevor der sichtbare Bereich neu gezeichnet wird.
- Nutzerführung und Fehlermeldungen konkret formulieren; destruktive Aktionen eindeutig kennzeichnen.

## Listen und Auflösungen

- Einträge innerhalb jeder fachlichen Gruppe alphabetisch sortieren; Gruppentitel einheitlich orange und semibold darstellen. Programmnamen nutzen auch bei nicht installierten Programmen die normale Schrift, nicht Fettschrift. Ein deaktiviertes Kontrollkästchen darf den Namen nicht unleserlich machen.
- Programmzeilen zeigen Kontrollkästchen, Kategoriesymbol und Namen mit gleichmäßigen Abständen. Lange Namen dürfen umbrechen; die gemessene Zeilenhöhe muss Text und Rahmen vollständig aufnehmen. Zeilenrahmen weder überlappen noch an Nachbarzeilen oder Kartenrändern abschneiden; Hover, Auswahl und Fokus separat sichtbar halten.
- Spielauflösungen verwenden ebenfalls das Gamepad-Symbol und stehen pro erkanntem Spiel im Format `Spiel | Breite × Höhe`. Die Bildwiederholrate bleibt in der Game-Liste ausgeblendet. Lehnt Windows den Modus auf dem Hauptmonitor ab, folgt dem Spielnamen `(nicht unterstützt)` beziehungsweise `(not supported)` und das Kästchen ist gesperrt. Fehlende Auflösungen und nicht prüfbare Modi eindeutig kennzeichnen.
- Nicht installierte oder nicht gefundene Programme in einer auf- und zuklappbaren eigenen Rubrik zeigen. Der Hinweis muss erläutern, dass eine Suche Installationen übersehen kann. Listeninhalte nicht allein über Farbe unterscheiden.
- Bei schmalem Hauptfenster stehen Programmübersicht, Auflösungen und Startprotokoll untereinander. Auflösungszeilen dürfen bei Platzmangel umbrechen.

## Dropdowns und Dialoge

- Dropdownfelder in Hauptfenster und Einstellungen verwenden dieselbe dunkle Gestaltung, Rahmenrundung und denselben klar erkennbaren Pfeil rechts. Höhe, Innenabstand, Hover und Fokus folgen demselben Muster; Listeneinträge bleiben in beiden Sprachen und bei DPI-Skalierung lesbar.
- Einstellungen und Info sind modale Dialoge des Hauptfensters: auf dessen Monitor und möglichst mittig über dem Besitzer öffnen, an die Arbeitsfläche anpassen und bei nicht verfügbarem Monitor auf den Hauptmonitor ausweichen. Das Hauptfenster darf erst nach Schließen des Dialogs wieder bedienbar sein. Titel- und Taskleistenicon verwenden das Launcher-Icon.
- Ist die Arbeitsfläche kleiner als der skalierte Dialoginhalt, bleiben Schrift und Bedienelemente in der eingestellten Skalierung. Der Inhalt ist per Scrollleiste erreichbar. Bei Tastaturfokus scrollt das fokussierte Element in den sichtbaren Bereich.
- Info-Inhalte in klar benannte Gruppen wie Spiele, Apps und Werkzeuge unterteilen; innerhalb der Gruppen alphabetisch sortieren. Auch Dialogüberschriften, Abstände und Schaltflächen folgen denselben Schrift- und Farbregeln wie das Hauptfenster.
- Info in der Reihenfolge Spiele und Apps, Hinweis zur Erkennung, Spielauflösung, Werkzeuge und Empfehlungen aufbauen. Dual Monitor Tools und Intelligent Standby List Cleaner erhalten jeweils eine eigene Überschrift und einen eigenen Textblock. Diagnose zeigt den Zweck des lokalen Berichts und die Zieladresse von „Fehler melden“. Die Adresse bleibt in kleinen Dialogen lesbar und kopierbar.
- Kurze Werkzeugbeschreibungen nennen die Funktion, einen konkreten Einsatzfall und gegebenenfalls die erforderliche Einstellung im jeweiligen Werkzeug.

## Sichtprüfung vor Abschluss

- Hauptfenster, Einstellungen, Info und weitere geänderte Dialoge bei Deutsch und Englisch prüfen: Überschriftengewichte, Dropdownpfeile, Icons, Rahmen, Abstände, Hover und Fokus vergleichen.
- Installierte und nicht installierte Einträge, lange Namen, volle Listen, fehlende Auflösung und gesperrte Modi prüfen. Bei mehreren DPI-Werten und kleinen Arbeitsflächen sicherstellen, dass nichts überlappt oder abgeschnitten wird und alles erreichbar bleibt.
- Dialogposition und Modalität auf einem Nebenmonitor prüfen; Monitorverlust und Fallback getrennt prüfen. Automatisierte Ergebnisse und tatsächlich beobachtete Oberflächenprüfungen gesondert berichten.

## Technische Qualität

- Pro Monitor DPI beachten, Geometrie und Schrift über 96-DPI-Basiswerte skalieren. Bei kleinen Arbeitsflächen Inhalte erreichbar halten; Monitor-Fallback berücksichtigen.
- Tastaturbedienung, Screenreader-Namen, Tab-Reihenfolge und sichtbaren Fokus erhalten. Tooltips ergänzen, ersetzen aber keine zugänglichen Namen.
- Bei UI-Änderungen beide Sprachen, Hover, Fokus, deaktivierte Zustände, verschiedene DPI und kleine Fenster überprüfen. Automatisierte Tests und tatsächlich sichtbare Prüfung getrennt berichten.

- Beim Auf- und Zuklappen von Listen nur geänderte Bedienelemente neu positionieren und den Hintergrund nicht unnötig löschen; unveränderte Bereiche bleiben sichtbar.
