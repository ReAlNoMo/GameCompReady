# GameCompReady

**A Windows launcher for competitive gaming, built around FACEIT and Counter-Strike 2.**

[Deutsch](README.de.md) · [User guide](Native/Full/Guide.md) · [Report a problem](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml)

Save your game, voice chat and Windows tools in one profile. Press **RUN** when you're ready to play. With FACEIT Anti-Cheat selected, GameCompReady waits until it detects that you're signed in and connected before it starts the game.

## The philosophy behind GameCompReady

When the same PC is used for work and gaming, the programs you need for a match can stay closed until you play. A profile starts the apps you chose for that session.

## Getting started

1. Download the ZIP from [GitHub Releases](https://github.com/ReAlNoMo/GameCompReady/releases) when a release is available. Extract the complete archive and open `GameCompReady.exe` on 64-bit Windows. Install your games and clients separately.
2. Select your game, voice chat and tools. Save your selection as a profile. GameCompReady selects the required game platform where applicable.
3. For FACEIT with CS2, select **Counter-Strike 2**, **FACEIT** and **FACEIT Anti-Cheat**. Press **RUN**. Sign in to Anti-Cheat if prompted. The launcher continues when it detects the connection. Follow the **Launch log** for progress.

### First launch on Windows

Code signing is in progress. For a ZIP you obtained from the official project download, if SmartScreen only warns about an unrecognized app, choose **More info → Run anyway** when available. Stop if Windows reports malware or your device blocks the action. [Microsoft SmartScreen guidance](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/publish-first-app#step-6-handle-smartscreen-for-new-apps)

## Set up your profile

- **Games:** Counter-Strike 2, PUBG: Battlegrounds, Apex Legends, Call of Duty, Overwatch 2, VALORANT, Rainbow Six Siege X and CrossFire. See [supported editions and display options](Native/Full/Guide.md#games-and-display).
- **Voice chat:** Discord, Dorion, Vesktop, TeamSpeak 3 and TeamSpeak 6.
- **Windows tools:** Dual Monitor Tools can lock the pointer to your main display with a configured shortcut. Intelligent Standby List Cleaner (ISLC) can help with stutter related to standby memory. Results depend on the cause of the stutter.
- **Display:** Optionally apply a supported game resolution to your main display before launch. Use **Restore display** to return to the saved display setup.

## Keep your games up to date

Open the relevant game client before your session, or let it start with Windows if you want it to check for patches in the background. Whether patches download automatically depends on each client's settings.

| Game client | Games it updates |
| --- | --- |
| [Steam](https://help.steampowered.com/en/faqs/view/71AB-698D-57EB-178C) | CS2, PUBG, Apex Legends, Call of Duty, Overwatch 2 and Rainbow Six Siege X for Steam installations |
| [Riot Client](https://www.riotgames.com/en/news/riot-client-background-patching-valorant) | VALORANT |
| [Ubisoft Connect](https://www.ubisoft.com/en-gb/help/connectivity-and-performance/article/changing-download-options-in-ubisoft-connect/000061161) | Rainbow Six Siege X for Ubisoft Connect installations |
| CrossFire launcher | CrossFire. Use the launcher for your regional edition. |

## Update GameCompReady

When a new ZIP is available, close GameCompReady and extract the complete ZIP to update manually. Your profiles are kept in your Windows user folder.

**Planned:** Automatic installation of verified updates once code signing and the public release process are ready.

## Get help

Use **Settings → Diagnostics → Report a bug** to open the report form in your browser. Include your version, the steps to reproduce the issue and only the relevant, reviewed lines from the launch log. [User guide](Native/Full/Guide.md)
