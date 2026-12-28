<h1>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="Assets/Heading-Dark.png">
    <source media="(prefers-color-scheme: light)" srcset="Assets/Heading-Light.png">
    <img alt="GameCompReady" src="Assets/Heading-Light.png" width="270">
  </picture>
</h1>

**A Windows launcher for competitive gaming, built around FACEIT and competitive games.**

[Deutsch](README.de.md) · [User guide](Native/Full/Guide.md) · [Report a problem](https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml)

Pick a profile and press **RUN**. GameCompReady starts the game, voice chat and Windows tools you chose for that session. Create a FACEIT profile for your matches and separate profiles for your other competitive games.

## 💡 The philosophy behind GameCompReady

If you work and play on the same PC, keep the match setup out of your workday. Leave gaming apps you only use during matches out of Windows startup. With fewer programs launching at sign-in, Windows has less to load before you can get to work, and those apps stay closed until you need them.

- **Get your session ready in one click.** Once your profile is set up, press **RUN** and grab a drink or a snack while your clients, voice chat and game start. If FACEIT Anti-Cheat needs you to sign in, do that first. GameCompReady waits for the connection and then continues.
- **Keep the setup lightweight.** GameCompReady is a native Windows app. It can minimize to the taskbar or tray after launch, or exit when its follow-up checks are done. The apps in your session can keep running on their own.
- **Switch between your game and desktop more smoothly.** If you play at a different resolution, GameCompReady can set the Windows main display to that resolution before the game starts, provided Windows supports the mode. With the game and desktop at the same resolution, Windows can switch between them without an extra resolution change. Use **Restore Original Settings** to return to your saved display setup, desktop colors and Windows playback output. In **Original Settings → Game Custom Audio**, the bold name shows your original Windows playback output, and **Choose audio output for gaming:** expands to show the options for the session. [Playback setup and restore](Native/Full/Guide.md#choose-a-playback-output)

## 🚀 Getting started

1. **Open GameCompReady.** Download the ZIP from [GitHub Releases](https://github.com/ReAlNoMo/GameCompReady/releases). Extract the complete archive and open `GameCompReady.exe` on 64-bit Windows without administrator rights. Install your games and their clients separately.
2. **Save a profile.** Select one game under **Games** and the voice chat and tools you want for that session. **Game Custom Resolution** and **Game Custom Colors** show the selected game. GameCompReady includes the required game platform where applicable. Save the profile so you can reuse it later.
3. **Start your session.** Choose the profile and press **RUN**. For a FACEIT session, include **FACEIT** and **FACEIT Anti-Cheat**. If prompted, sign in to Anti-Cheat. The **Launch Log** shows what's already running and what needs your attention. Use **Cancel launch** to stop the remaining steps. GameCompReady attempts to restore affected settings.

### 💾 Saving and Backing Up Profiles

The save icon is highlighted when your profile has unsaved changes. When closing the launcher or switching profiles, choose **Save**, **Discard** or **Cancel**. **RUN** saves the active profile before launching.

In **Settings → Profiles**, use **Export all profiles** to create a JSON backup and **Import profiles** to add profiles from a backup. Existing profiles are preserved, and imported profiles with matching names receive a numbered suffix. See the [profile backup instructions](Native/Full/Guide.md#saving-and-backing-up-profiles).

### 🛡️ First launch on Windows

The current builds are unsigned. Code signing is planned for a later release. Open only a complete ZIP from an official project download or one sent directly by the maintainer. If Microsoft Defender SmartScreen warns that this verified app is unrecognized, choose **More info → Run anyway** when Windows offers it. Stop if Windows reports malware or your device policy blocks the launch. [Microsoft SmartScreen guidance](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/publish-first-app#step-6-handle-smartscreen-for-new-apps)

## 🖼️ Interface and launch log

**GameCompReady before a session.** The FACEIT profile groups the game, voice chat, Windows tools and optional display mode.

<img src="Assets/Screenshots/gamecompready-interface.png" width="560" alt="GameCompReady main window showing the FACEIT profile with selected applications and game resolution">

**A completed FACEIT launch.** The full log shows FACEIT Anti-Cheat readiness, the display and color changes, the CS2 start and the priority checks. The final entries show that Windows audio and game colors were restored.

<img src="Assets/Screenshots/gamecompready-faceit-launch-log.png" width="560" alt="Full GameCompReady log showing a successful FACEIT and CS2 launch, priority checks and the settings reset">

## 🎮 What you can put in a profile

A profile can launch any combination of the available apps below, with up to one game.

- **🎯 Games.** Choose Counter-Strike 2, PUBG: Battlegrounds, Apex Legends, Call of Duty, Overwatch 2, VALORANT, Rainbow Six Siege X or CrossFire. [Supported editions and display options](Native/Full/Guide.md#games-and-display)
- **Platforms.** Select Steam, Riot Client or Ubisoft Connect. When a game requires a platform, GameCompReady selects it automatically. The Steam edition of Rainbow Six Siege X requires both Steam and Ubisoft Connect.
- **FACEIT.** Add FACEIT and FACEIT Anti-Cheat as separate entries. If Anti-Cheat is selected alongside a game, GameCompReady waits until it confirms the connection before starting the game.
- **💬 Voice chat.** Start Discord, TeamSpeak 3 or TeamSpeak 6 alongside your game. Dorion and Vesktop are listed under **Voice Chat - Alternatives**.
- **🛠️ Windows tools.** With a shortcut configured in **Dual Monitor Tools**, you can lock the pointer to your main display so a stray click on a second monitor doesn't take you out of the game. **Intelligent Standby List Cleaner (ISLC)** can clear the Windows standby memory cache and may help if standby memory is contributing to stutter.
- **Game Custom Resolution.** Enable the selected game's detected resolution on the Windows main display when the game and display mode support it. [Resolution setup and restore](Native/Full/Guide.md#apply-and-restore-the-display-mode)
- **Game Custom Colors.** Save and enable color settings for the selected game on the main display. The available controls depend on the graphics driver. [Color setup and restore](Native/Full/Guide.md#game-custom-colors)
- **Game Custom Audio.** Choose a Windows playback output, such as a headset, or keep the current Windows default. This choice is local to the PC and is omitted from profile exports. [Playback setup and restore](Native/Full/Guide.md#choose-a-playback-output)

### Live Testing Pending

These games and clients are listed in GameCompReady. Their launch through GameCompReady has yet to be verified on a live installation.

- Apex Legends (Steam required)
- Call of Duty (Steam required)
- CrossFire
- Overwatch 2 (Steam required)
- PUBG: Battlegrounds (Steam required)
- Rainbow Six Siege X (Steam and Ubisoft Connect for the Steam edition, Ubisoft Connect for the supported standalone edition)
- Riot Client
- Ubisoft Connect
- VALORANT (Riot Client required)

## 🎨 Game Custom Colors

Under **Original Settings → Game Custom Colors**, adjust the colors for the game selected under **Games**. GameCompReady applies the selected colors to the Windows main display before launch. **Restore Original Settings** restores the saved desktop colors.

- **AMD Adrenalin Edition** supports color temperature, brightness, hue, contrast and saturation.
- **NVIDIA graphics driver (experimental)** can expose **Digital Vibrance** and **Hue** on the main display with HDR and Windows Advanced Color turned off. **Live testing on NVIDIA hardware is pending**, including the visible effect and restoring the original settings. See the [NVIDIA test steps](Native/Full/Guide.md#testing-nvidia-game-custom-colors).

## 📥 Recommendation: keep your games up to date

Open the client that updates your game a little before you plan to play. If your client supports background updates, you can leave it open or let it start with Windows. That gives it time to download a patch before your team is ready. Automatic downloads depend on the client's settings.

- **[Steam](https://help.steampowered.com/en/faqs/view/71AB-698D-57EB-178C)** updates your Steam installations of CS2, PUBG, Apex Legends, Call of Duty, Overwatch 2 and Rainbow Six Siege X.
- **[Riot Client](https://www.riotgames.com/en/news/riot-client-background-patching-valorant)** updates VALORANT.
- **[Ubisoft Connect](https://www.ubisoft.com/en-gb/help/connectivity-and-performance/article/changing-download-options-in-ubisoft-connect/000061161)** updates Rainbow Six Siege X installations managed by Ubisoft Connect.
- **CrossFire launcher.** Use the launcher for your regional edition to check for CrossFire updates.

## 🔄 Update GameCompReady

When a new ZIP is available, close GameCompReady and extract the complete ZIP to update manually. Your profiles stay in your Windows user folder.

**In-app updates are temporarily disabled.** The update check and automatic installation will return once the signed release process is ready.

## 🐛 Get help

Open **Settings → Diagnostics → Report a bug** to start a report in your browser. Include your version, the steps to reproduce the problem and only the relevant, reviewed lines from the launch log. [User guide](Native/Full/Guide.md)

For a suspected vulnerability, follow the private reporting instructions in the [security policy](SECURITY.md).

## Development and AI assistance

ReAlNoMo maintains GameCompReady and decides what to release. OpenAI Codex carries out a substantial part of the implementation and helps prepare the documentation and automated tests.
