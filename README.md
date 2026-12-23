# 🎮 GameCompReady

**Get your competitive gaming setup ready from one place.**

[Report a problem / Fehler melden](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml)

GameCompReady is a native Windows launcher for starting the applications you select, managing reusable profiles and keeping an eye on the launch sequence. The game catalog includes CS2, PUBG: Battlegrounds, Apex Legends, Call of Duty, Overwatch 2, VALORANT, Rainbow Six Siege X and CrossFire. Game detection and launch support depend on the installation edition and launcher; see the user guide for current limits.

> **Deutsch:** GameCompReady startet ausgewählte Programme und auf Wunsch ein unterstütztes Spiel pro Profil. Die Erkennung und der Start hängen von Spielversion und Launcher ab. Einzelheiten stehen in der [Anleitung](Native/Full/Anleitung.md).

---

## 💡 The philosophy behind GameCompReady

Keep gaming clients, voice chat and tools out of Windows startup when you use them only during gaming sessions. When you are ready to play, choose a profile and use **RUN** to start its apps together. Leaving Steam in Windows startup can give it time to download game updates before you play.

## 🚀 Getting started

The current source version is **1.15.14**. The GitHub repository is private and has no downloadable release. Repository access is required for Issues and Releases. To try the current version, build it from source as described below.

> **Deutsch:** Aktuell ist der Quellstand **1.15.14**. Das GitHub-Repository ist privat und enthält derzeit kein Release zum Herunterladen. Für Issues und Releases brauchst du Zugriff. Die Schritte für einen lokalen Build stehen weiter unten.

1. When a release is available, download the ZIP from [GitHub Releases](https://github.com/ReAlNoMo/GameCompReady/releases). For a local build, use the output folder from the build steps below.
2. Extract the complete archive to a folder you want to keep, then start `GameCompReady.exe` from that folder.
3. Review the detected applications, select what you want to start and save the selection as a profile.
4. Select **RUN** to launch the profile. The launch log reports progress and problems.

The native executable does not require PowerShell scripts at runtime. Desktop and Windows startup shortcuts point to the executable's current location; update them if you move the folder.

**First launch on Windows.** Microsoft Defender SmartScreen may show “Windows protected your PC” or report an unknown publisher when you start an unsigned build. Continue only if you downloaded the ZIP directly from the [official GameCompReady Releases page](https://github.com/ReAlNoMo/GameCompReady/releases) and Windows is only warning about an unrecognized app. If Windows reports malware or your device blocks the file, stop. SmartScreen can also flag a newly signed file while it builds a reputation. [Microsoft SmartScreen documentation](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation)

> **Erster Start unter Windows.** Bei einer unsignierten Version kann Microsoft Defender SmartScreen „Der Computer wurde durch Windows geschützt“ oder einen unbekannten Herausgeber melden. Setze den Start nur fort, wenn das ZIP direkt von der [offiziellen GameCompReady-Downloadseite](https://github.com/ReAlNoMo/GameCompReady/releases) stammt und Windows lediglich vor einer unbekannten App warnt. Meldet Windows Schadsoftware oder blockiert dein Gerät die Datei, brich den Start ab. SmartScreen kann auch bei einer neu signierten Datei warnen. [Microsoft-Dokumentation zu SmartScreen](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation)

## Updates

The launcher checks the latest stable public GitHub release in the background when its window starts. It does this without GitHub credentials, so it cannot read releases in a private repository. To check on demand, use **Settings → Updates → Check for updates**. A supported newer release offers **Update now** or **Later**. **Install verified updates automatically** is off by default. When enabled and saved, it allows the launcher to install a verified update found during the startup check when the profile has no unsaved changes and the profile name field is idle. Builds without a pinned publisher certificate can only offer to open the release page.

The updater replaces `GameCompReady.exe` and restarts the launcher. Use the complete [release ZIP](https://github.com/ReAlNoMo/GameCompReady/releases) if the updater directs you to the release, verification fails, or the release updates the helper, artwork or documentation. Close GameCompReady before replacing the files, or extract the ZIP into a new folder. Your profiles are stored separately under your Windows account.

## ⚙️ Requirements

| Requirement | Details |
|---|---|
| Windows | 64-bit Windows; intended primarily for Windows 11 |
| Game and platform | Steam and Counter-Strike 2 must be installed separately to start CS2 |
| Optional apps | Install any other applications you wish to use separately |

## 🧩 Features

- **Application discovery:** detect supported installed programs and repeat the search after installing new ones. Already-running programs are recognized.
- **Profiles:** choose applications, create and delete profiles, and save a selection without starting it.
- **Games and launchers:** selecting a supported game also selects its required platform. Select up to one game per profile. GameCompReady waits for CS2's game window or for the process of another supported game. See the [game and display support table](Native/Full/Anleitung.md#spiele-und-anzeige--games-and-display) for editions and requirements.
- **Launch order and priority:** selected FACEIT apps → desktop tools → voice apps → game platforms → Anti-Cheat readiness check when selected → optional display change → game. For a confirmed new game process, GameCompReady attempts **High** priority and rechecks after 45 and 75 seconds. It also checks on return to the CS2 window while GameCompReady is running.
- **FACEIT Anti-Cheat** waits for the Anti-Cheat process and checks its accessible window when Anti-Cheat and a game are selected. Game launch continues after the launcher detects both `LOGOUT` and `Connected`. `LOGIN WITH FACEIT` takes precedence. An unreadable or uncertain status keeps game launch paused. Close GameCompReady to cancel the wait.
- **Optional display mode:** apply a safely detected game resolution to the Windows main display when supported. Save the original display state and desktop icon positions, and restore them with **Restore display**. An unsupported game resolution disables the selection. If Explorer returns a stale desktop item list during reset, the launcher refreshes the view and retries the comparison once. Monitor topology and available modes can restrict this operation; minimized and maximized windows are excluded from the additional secondary-window restoration.
- **Desktop integration:** create the **GCR** launcher shortcut and **GCR Display Reset** display shortcut, optionally start the launcher with Windows, and choose taskbar or tray minimization or exit after a successful launch. When priority checks are active, exit waits for the remaining checks or, for CS2, until the game closes.
- **Multi-monitor placement:** choose a launcher monitor and starting corner; the main monitor is used as a fallback if the selected monitor is unavailable.
- **German and English:** switch the interface language in the launcher.
- **Diagnostics:** export a local JSON report to help investigate issues. Reports are not sent automatically; review their contents before sharing.

## 🔐 Local data and privacy

Profiles and native settings are stored for the current user at `%LOCALAPPDATA%\CS2-Initializer\NativeGuiSettings.json`. Display backups and local event records also use this per-user directory. The old and new launcher share this data and cannot run simultaneously. An existing CS2 Launcher startup shortcut is not automatically migrated; disable the old shortcut before enabling GameCompReady startup to prevent conflicts. When native settings are absent, the launcher may read the previous PowerShell `GuiSettings.json` as a starting point without overwriting it.

The diagnostic export stays on your device. It can include Windows and driver versions, hardware and display configuration, security feature status, selected apps, error codes and past launch events. Review any excerpts before sharing them.

## 🐛 Report a problem

Use **Settings → Diagnostics → Report a bug** or open the [bug report form](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml) directly, then sign in to a GitHub account with repository access. Include your GameCompReady version, the steps to reproduce the problem, and what you expected to happen. For launch problems, copy only the relevant, reviewed lines from **Launch log** or from the local **Settings → Diagnostics → Export diagnostics** report. Remove personal data and keep the full JSON export local. In a public repository, issues and their attachments are public.

> **Deutsch:** Öffne über **Einstellungen → Diagnose → Fehler melden** oder direkt über den [Link zum Fehlermeldeformular](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml) das GitHub-Formular. Gib die Version und die Schritte zum Nachstellen an. Übernimm aus dem Startprotokoll oder dem lokalen Diagnosebericht nur die geprüften Zeilen zum Fehler. In einem öffentlichen Repository sind auch Issues und Anhänge öffentlich.

Issue notifications follow each maintainer's GitHub settings. The report form attaches only what you submit. In the repository, select **Watch → Custom → Issues** and choose GitHub or email delivery in notification settings. [GitHub notification settings guide](https://docs.github.com/en/subscriptions-and-notifications/get-started/configuring-notifications)

## 🛠️ Source and build

The native implementation and build entry point are in [`Native/Full`](Native/Full). Run [`Build-NativeDraft.ps1`](Native/Full/Build-NativeDraft.ps1) with a compatible Zig compiler supplied through its `-Zig` parameter. The build was verified with Zig 0.15.2 on Windows.

Build both executables and run the Windows native test suite from the repository root:

```powershell
$zig = 'C:\Tools\zig\zig.exe'
$out = New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ('GCR-' + [guid]::NewGuid()))
.\Native\Full\Build-NativeDraft.ps1 -Zig $zig -OutputPath (Join-Path $out.FullName 'GameCompReady.exe')
.\Tests\Invoke-NativeTests.ps1 -Zig $zig
```

The build produces `GameCompReady.exe` and `GameCompReady-Updater.exe` in the output folder. Copy `Native/Full/Anleitung.md` and `LICENSE` (as `LICENSE.txt`) alongside them for a distributable package. The [user guide](Native/Full/Anleitung.md) covers display recovery and edition limits. The [UI style guide](STYLEGUIDE.md) covers interface changes and verification.

### Prepare a signed release

1. Set the Windows file version in [`VersionInfo.h`](Native/Full/VersionInfo.h) to `X.Y.Z.0` and the product version to `X.Y.Z`. Use the exact stable release tag `vX.Y.Z`.
2. Build to a fresh public output folder. The build uses the built-in GameCompReady category symbols and excludes third-party game artwork. Supply `-UpdatePublisherSha256` with the 64 hexadecimal digits of the SHA-256 hash of the public signer's DER certificate. For an exported DER `.cer` file, use `Get-FileHash -Algorithm SHA256 <certificate.cer>`. The build puts the same certificate hash in the launcher and updater. Keep the signing private key and any private-key export out of the repository and release files.
3. Sign and timestamp `GameCompReady.exe` and `GameCompReady-Updater.exe` with the publisher's code-signing certificate. Verify both with `signtool verify /pa` before packaging. Use the final signed files for all published artifacts. [Microsoft SignTool guide](https://learn.microsoft.com/en-us/windows/win32/seccrypto/using-signtool-to-sign-a-file)
4. After release approval from René, publish a ZIP containing the two signed EXEs, `Anleitung.md` and `LICENSE.txt`. Keep debug symbols, local settings, reports and backups out of the release. If the launcher is compatible with the updater and assets already installed, also publish a single signed asset named exactly `GameCompReady.exe` with the asset label `GameCompReady launcher-only v1`. Leave out the standalone asset for releases that require a newer updater or other files. Compare the SHA-256 of the final signed launcher with the uploaded asset's `sha256:` digest in the Releases API. Signing and timestamping change the executable's file hash. [GitHub release asset API](https://docs.github.com/en/rest/releases/assets)

`GameCompReady-Updater.exe` verifies the executable's GitHub SHA-256 digest, Windows Authenticode signature, pinned publisher certificate hash and embedded version before replacing the launcher. It keeps a copy of the previous executable and attempts to restore it if the new process fails to send its startup signal. A new publisher certificate changes the pin. Deliver that change through a trusted ZIP containing both programs.

The current updater pins the exact signing certificate. When selecting a signing provider, check whether you can use the same certificate across releases until renewal. For the first publicly signed version and whenever the certificate changes, distribute both executables in the complete ZIP. Automatic replacement is available for compatible releases signed with the certificate pinned in the installed copy.

The current local executables are unsigned. The signed update path has been tested locally with a temporary test certificate. Download and installation from a production-signed public release still need verification.

## 📄 License and acknowledgements

GameCompReady source is provided under the [MIT License](LICENSE). The launcher draws its controls, monitor choices, position symbols and program category icons from project-owned artwork. The project is independent of the named game and app providers. The owners retain their rights to their names, marks and artwork. See the [game artwork sources and rights review](Native/Full/Assets/GameIcons/SOURCES.md).
