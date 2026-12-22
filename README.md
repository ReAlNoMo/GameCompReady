# 🎮 GameCompReady

**Get your competitive gaming setup ready from one place.**

[Report a problem / Fehler melden](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml)

GameCompReady is a native Windows launcher for starting the applications you select, managing reusable profiles and keeping an eye on the launch sequence. Its current game integration is **Counter-Strike 2 via Steam**; the name is game-independent, but other games are not yet supported.

> **Deutsch:** GameCompReady startet ausgewählte Programme und optional CS2 über Steam. Profile, Anzeigewechsel und Diagnosebericht helfen dabei, das Setup für ein Match vorzubereiten. Die aktuelle Spielintegration unterstützt CS2.

---

## 🚀 Getting started

1. Download the ZIP from [Releases](https://github.com/ReAlNoMo/GameCompReady/releases/latest).
2. Extract the complete archive to a folder you want to keep, then start `GameCompReady.exe` from that folder.
3. Review the detected applications, select what you want to start and save the selection as a profile.
4. Select **RUN** to launch the profile. The launch log reports progress and problems.

The native executable does not require PowerShell scripts at runtime. Desktop and Windows startup shortcuts point to the executable's current location; update them if you move the folder.

## ⚙️ Requirements

| Requirement | Details |
|---|---|
| Windows | 64-bit Windows; intended primarily for Windows 11 |
| Game and platform | Steam and Counter-Strike 2 must be installed separately to start CS2 |
| Optional apps | Install any other applications you wish to use separately |

## 🧩 Features

- **Application discovery:** detect supported installed programs and repeat the search after installing new ones. Already-running programs are recognized.
- **Profiles:** choose applications, create and delete profiles, and save a selection without starting it.
- **CS2 and Steam:** selecting CS2 also selects Steam. The launcher waits for the game window and reports the result.
- **FACEIT Anti-Cheat:** when selected with CS2, the launcher waits for the Anti-Cheat process and checks the accessible window for `Connected`. If it cannot read the status, it asks for confirmation before starting CS2. A process check does not guarantee match eligibility.
- **Optional display mode:** apply the detected CS2 resolution to the Windows main display when supported. Save the original display state and desktop icon positions, and restore them with **Restore display**. Monitor topology and available modes can restrict this operation; minimized and maximized windows are excluded from the additional secondary-window restoration.
- **Desktop integration:** create launcher and display-reset shortcuts, optionally start the launcher with Windows, and choose taskbar or tray minimization.
- **Multi-monitor placement:** choose a launcher monitor and starting corner; the main monitor is used as a fallback if the selected monitor is unavailable.
- **German and English:** switch the interface language in the launcher.
- **Diagnostics:** export a local JSON report to help investigate issues. Reports are not sent automatically; review their contents before sharing.

## 🔐 Local data and privacy

Profiles and native settings are stored for the current user at `%LOCALAPPDATA%\CS2-Initializer\NativeGuiSettings.json`. Display backups and local event records also use this per-user directory. The old and new launcher share this data and cannot run simultaneously. An existing CS2 Launcher startup shortcut is not automatically migrated; disable the old shortcut before enabling GameCompReady startup to prevent conflicts. When native settings are absent, the launcher may read the previous PowerShell `GuiSettings.json` as a starting point without overwriting it.

Diagnostics may include Windows, hardware, display, application and launch status, error codes and local events. They are intended to exclude full application paths and credentials, but inspect a report before sharing it.

## 🐛 Report a problem / Fehler melden

Open the [bug report form](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml). Include your GameCompReady version, the steps to reproduce the problem, and what you expected to happen. For launch problems, you can paste the relevant, reviewed lines from **Launch log** or your local diagnostics report.

> **Deutsch:** Öffne das [Fehlermeldeformular](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml). Gib die Version, die Schritte zum Nachstellen und das erwartete Verhalten an. Bei Startproblemen kannst du die relevanten, geprüften Zeilen aus dem **Startprotokoll** oder dem lokalen Diagnosebericht einfügen.

Issues and their attachments are public. Remove personal data and keep the full diagnostics export on your device.

## 🛠️ Source and build

The native implementation and build entry point are in [`Native/Full`](Native/Full). Run [`Build-NativeDraft.ps1`](Native/Full/Build-NativeDraft.ps1) with a compatible Zig compiler supplied through its `-Zig` parameter. The build was verified with Zig 0.15.2 on Windows. The build script is a development tool; the resulting native executable does not need them at runtime.

See the [user guide](Native/Full/Anleitung.md) for additional details and display recovery limitations.

## 📄 License and acknowledgements

GameCompReady source is provided under the [MIT License](LICENSE). Third-party icon paths use Lucide/Feather artwork; see the bundled [Lucide license notice](Hilfe/Lizenzen/Lucide.txt). Steam, Counter-Strike 2, FACEIT, Discord, TeamSpeak and other third-party names and marks belong to their respective owners; this project is independent of those providers.
