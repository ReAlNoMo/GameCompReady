# GameCompReady user guide

[Deutsch](Anleitung.md)

GameCompReady is built around FACEIT and a range of competitive games. A profile starts the game, voice chat and Windows tools you use for that session.

## Start a session

The launcher starts selected applications and optionally one supported game per profile. The native `GameCompReady.exe` does not require PowerShell scripts at runtime. It is intended for 64-bit Windows, primarily Windows 11. Install games, their platforms and optional apps separately. Open GameCompReady normally, without administrator rights. **RUN** stops before launching any selected apps if GameCompReady is elevated or cannot verify its own elevation status.

**First launch on Windows.** The current builds are unsigned. Code signing is planned for a later release. Open only a complete ZIP from an official project download or one sent directly by the maintainer. If Microsoft Defender SmartScreen warns that this verified app is unrecognized, choose **More info → Run anyway** when Windows offers it. Stop if Windows reports malware or your device policy blocks the launch. [Microsoft SmartScreen guidance](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/publish-first-app#step-6-handle-smartscreen-for-new-apps)

1. Start `GameCompReady.exe`. Installed applications are detected on first launch. Select **Detect installed apps** to repeat the search later.
2. Select a profile and check the applications to start. You can start apps without choosing a game or select one game under **Games**. Selecting a game also selects its required platforms, such as Steam for CS2. The **FACEIT** group contains separate entries for FACEIT and FACEIT Anti-Cheat. Expand **Not Installed** to see apps the scan did not find. Some installations can be missed, so scan again after installing or moving an app.
3. Use the **DE/EN** button to switch languages. Hover over an icon to see what it means. In **Settings**, choose the launcher monitor, **Left** or **Right** for its starting position, Windows startup and whether to minimize to the taskbar or system tray. If the chosen monitor is unavailable, the main display is used as a fallback. **Start with Windows** opens GameCompReady when you sign in. Use **RUN** when you want to start a profile.
4. **RUN** applies the chosen playback output before starting any applications. The selected FACEIT apps start first, followed by desktop tools, voice apps and required game platforms. It recognizes applications already running. It then verifies the selected Anti-Cheat, applies the selected resolution and colors if needed, and launches the game. When a game and FACEIT Anti-Cheat are selected, the launcher waits up to 30 seconds for the Anti-Cheat process, then checks for the accessible “LOGOUT” and “Connected” indicators. “LOGIN WITH FACEIT” keeps the launch paused. Open the Anti-Cheat window and sign in if necessary. Launch resumes when GameCompReady confirms the connection. Click **Cancel launch** to stop the remaining launch steps. GameCompReady attempts to restore the affected settings and reports any incomplete reset in the launch log. Applications that were already open or started by this run stay running. The launcher waits up to 180 seconds for the CS2 game window. For other games it checks whether the game process appears. The launch log shows which apps started, which were already running and which steps need attention.

**Use the main window.** Scroll within **Apps**, **Original Settings** or **Launch Log** when its contents overflow. Drag the top or bottom window edge to adjust its height. The **Information** button shows supported apps and games, recommended tools, the publisher and a link to the official GitHub repository.

## After the game starts

In **Settings**, enable **Exit after successful launch** to close the launcher once the selected programs have started successfully. It remains open if the launch fails. With automatic exit off, a successful game launch minimizes GameCompReady. Enable **Minimize to system tray** to use the notification area instead of the taskbar. Click the tray icon to reopen the launcher. Its right-click menu also offers **Open launcher** and **Exit**. After confirming a game launch, GameCompReady attempts to set the game's Windows process priority to **High** for the newly started process. GameCompReady checks the same process again 45 and 75 seconds after launch confirmation and reapplies **High** if Windows reports a lower priority and allows the change. The launch log records the checks and reports failures. For CS2, the launcher also checks the priority each time you return to the game window while the launcher is running. Windows Game Mode can change the priority when you switch away from the game. With automatic exit enabled, the launcher stays minimized until CS2 closes, or until the two follow-up checks finish for other games.

## Choose a playback output

In **Original Settings → Game Custom Audio**, the bold name shows the saved Windows multimedia output from before the first switch. With no backup, it shows the current Windows multimedia default. Scroll inside **Original Settings** to reach **Game Custom Audio** if needed.

Below the original output, expand **Choose audio output for gaming:** to select an active Windows playback device for the profile, such as a headset. The selected device is marked in the expanded list. **Keep Windows Default** leaves your current audio routing as it is. Save the profile to keep the selection, or press **RUN** to save and switch the output before the selected apps start.

GameCompReady sets the Windows playback defaults for Console, Multimedia and Communications. **Restore Original Settings** or **GCR Restore Original Settings** brings back the saved device for each role. If an original device is disconnected, the backup remains available. Reconnect the device and retry the reset. Apps with their own fixed output may continue using that device. Microphone, volume and mute settings stay as they are. If the profile's selected output is unavailable, the launch stops. Reconnect it or select another output before pressing **RUN** again. Output selections are local to this PC and are omitted from profile exports.

## Apply and restore the display mode

After a successful session, use **Restore Original Settings** or the matching desktop shortcut to restore the saved settings. Exiting the game or closing the launcher leaves the session settings in place.

Under **Original Settings**, the graphics adapter connected to the Windows main display appears below its original resolution.

To apply a supported resolution, select a game under **Games** and check its row under **Game Custom Resolution**. This card shows the selected game. Before launching the game, GameCompReady attempts to set the Windows main display to the detected resolution and a supported refresh rate. When the game and desktop use the same resolution, Windows can switch between them without an additional resolution change. The previous display mode and desktop icon positions are saved. When all displays already match the original topology, the launcher can archive the old backup and preserve current icon positions for the next launch. The launcher attempts to return displaced windows to secondary displays. Minimized and maximized windows are excluded. Use **Restore Original Settings** to restore the saved display. The desktop shortcut button creates **GCR** to open the launcher and **GCR Restore Original Settings** to restore the display, desktop icon positions, game colors and playback. If a name is taken, the launcher uses an available name. It attempts to place the links on the main display and reports when Explorer cannot confirm the position.

An ambiguous game configuration, unsupported mode, automatically arranged desktop icons or a changed monitor configuration may prevent the display change or restore. If the desktop items differ from the backup, GameCompReady refreshes the Explorer view once and compares the items again during the same reset. Icon positions are restored only if the full set matches. Read the status message and keep existing backup files if an error occurs. Use the previous PowerShell launcher to restore older PowerShell display snapshots.

## Saving and Backing Up Profiles

Enter a name and click the create icon to save a new profile based on the current selection and settings. Use the save icon to update the selected profile without launching it. The delete icon asks for confirmation and keeps at least one profile.

The save icon is highlighted when your profile has unsaved changes. On close or when switching profiles, choose **Save**, **Discard** or **Cancel**. **RUN** saves the active profile before launching. If saving fails, the changes stay in the launcher so you can retry. **Esc** and the dialog’s close button behave like **Cancel**.

Use **Settings → Profiles → Export all profiles** to create a JSON copy of your profiles, including any current edits. The archive includes selected apps, the game resolution options and saved game colors. Device-specific playback outputs, detected Windows paths and global launcher settings stay on the original PC. **Import profiles** adds profiles from that file without overwriting existing ones. Names that already exist receive a numbered suffix.

## Game Custom Colors

Select a game under **Games**, then expand its row under **Original Settings → Game Custom Colors**. Adjust the available colors using the sliders or number fields. Check the game to use those values for its next launch. Click **Save profile** to keep changes before switching profiles or closing the launcher. Pressing **RUN** also saves the current profile before launching.

Game Custom Colors requires **AMD Software: Adrenalin Edition** or an **NVIDIA graphics driver** on the GPU driving the Windows main display. AMD supports color temperature, brightness, hue, contrast and saturation. Adrenalin can stay closed and its **Custom Color** switch keeps its current setting.

NVIDIA support is experimental. It offers **Digital Vibrance** and **Hue** when the driver exposes the corresponding functions. The control panel can stay closed. NVIDIA exposes these controls through undocumented NVAPI functions, so availability can vary by driver and monitor. NVIDIA controls require a uniquely identified main display with Windows Advanced Color, including HDR, turned off. GameCompReady keeps AMD and NVIDIA profile values separate. **(not supported)** means that the software, driver or display could not be verified. [NVIDIA Control Panel Help](https://www.nvidia.com/content/Control-Panel-Help/vLatest/en-us/mergedProjects/Display/CS_Adjust_Color_Settings_Advanced.htm) · [NVIDIA NVAPI SDK](https://github.com/NVIDIA/nvapi) · [NVAPIWrapper implementation](https://github.com/falahati/NvAPIWrapper/blob/master/NvAPIWrapper/Native/DisplayApi.cs)

GameCompReady saves the desktop colors and the color temperature mode before the first change. Press **RUN** again to apply different colors on the same supported display, including while the selected game is running. The original backup stays available for **Restore Original Settings** or **GCR Restore Original Settings**. Keep the original monitor connected for the reset. A backup from an older version may briefly bring up Adrenalin to restore the saved **Custom Color** switch. If a reset fails, GameCompReady retains the color backup for another attempt.

NVIDIA's public output-color API covers signal settings such as color format and bit depth. GameCompReady leaves brightness, contrast, gamma and color temperature unavailable on NVIDIA because it cannot reliably restore the corresponding control-panel settings. [NVIDIA SDK reference](https://docs.nvidia.com/nvapi/group__dispcontrol.html) · [Microsoft gamma ramp notes](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-setdevicegammaramp)

### Testing NVIDIA Game Custom Colors

**Live testing on NVIDIA hardware is pending.** Automated tests cover how the launcher saves and restores settings with a simulated NVIDIA driver. The following steps check the effect and reset on a real NVIDIA display.

1. Note the current Digital Vibrance and Hue in NVIDIA Control Panel. Keep the same main display connected until the test is over.
2. In GameCompReady, expand an installed game. Change an available slider enough to see the effect, check the game and press **RUN**.
3. Confirm that the colors change on the main display. After the test, use **Restore Original Settings** and compare the values and the picture with the starting state.
4. Send the tester's NVIDIA model, driver version, monitor connection, HDR state and the relevant launch log if a slider is missing or the reset fails.

## Diagnostics and bug reports

Use **Settings → Diagnostics → Export diagnostics** to save a local JSON report. It can include Windows and driver versions, hardware, display topology, Windows security feature status, selected apps and error codes. See `events` and, when available, `persistentEvents` for launch and error records.

Use **Settings → Diagnostics → Report a bug** to open the displayed URL in your default browser. Sign in to GitHub to submit an issue. Include only reviewed, relevant lines from **Launch Log** or the JSON report. Remove personal information from the excerpt. Keep the complete JSON file on your PC.

For suspected vulnerabilities, use the private reporting form described in the [security policy](https://github.com/ReAlNoMo/GameCompReady/security/policy). Use the issue form for ordinary bugs.

## Profiles and local files

Profiles and native settings are stored in `%LOCALAPPDATA%\CS2-Initializer\NativeGuiSettings.json`. If native settings do not exist, the existing PowerShell `GuiSettings.json` is read as a starting point and is not overwritten. Display and playback backups and local events are also kept in this per-user directory. The EXE can run from any extracted folder. Update your desktop and startup shortcuts if you move it. GameCompReady and the old CS2 Launcher share local state and cannot run together. If the old launcher still starts with Windows, remove its startup shortcut before enabling the GameCompReady one.

## Update GameCompReady

Close GameCompReady, then use the complete ZIP from [GitHub Releases](https://github.com/ReAlNoMo/GameCompReady/releases). You can also extract it to a new folder and point your shortcuts there. Profiles and settings stay in your Windows user folder.

**In-app updates are temporarily disabled.** The planned update check will compare your installed version with the latest public GitHub release. Installing an executable update requires a valid code signature and a publisher certificate that matches the one configured in the installed launcher.

## Games and display

| Game | Platform or launch requirement | Game display detection |
| --- | --- | --- |
| Counter-Strike 2 | Steam | Resolution from the Steam account's config. Can apply the mode. |
| PUBG: Battlegrounds | Steam | Resolution. Can apply the mode when fullscreen is confirmed. |
| Apex Legends | Steam | Resolution. Can apply the mode when fullscreen is confirmed and the borderless option is off. |
| Call of Duty | Steam | Resolution detection unavailable. |
| Overwatch 2 | Steam | Resolution if readable. Display only. |
| VALORANT | Riot Client | Resolution. Can apply the mode with an unambiguous config and confirmed fullscreen mode. |
| Rainbow Six Siege X | Steam and Ubisoft Connect for the Steam edition. Ubisoft Connect for the standalone edition registered as product **635**. | Resolution when the config is unambiguous. Display only. |
| CrossFire | Region-dependent. Expects `CF_G4box.exe` beside the detected game executable. | Resolution detection unavailable. |

GameCompReady reuses the last detected path on startup. For the standalone Siege edition, that path must still identify the same file as the current Windows registration for Ubisoft product **635**. If you moved or reinstalled a game, use **Detect installed apps**. Other editions, installation layouts and full game launches on additional systems have only partial coverage.

The selected game’s resolution appears without a refresh rate. **(not supported)** means Windows does not confirm a compatible mode on its current main display and the checkbox is disabled. For switching, GameCompReady uses the saved refresh rate if Windows accepts it, or a tested alternative.

## Windows tools

Under **Info → Recommended Tools**, you can read about Dual Monitor Tools and ISLC. In DMT, you can configure a hotkey to lock your pointer to the main display when you open the CS2 menu with Esc. This keeps the pointer on that display and prevents accidental switches out of the game caused by clicks on another display. ISLC monitors the Windows standby memory cache and can clear it at configured thresholds or on demand. This may help with memory-related stutter. A custom timer resolution is optional in ISLC. [DMT cursor documentation](https://dualmonitortool.sourceforge.net/dmt_cursor.html) · [ISLC features](https://www.wagnardsoft.com/forums/viewtopic.php?t=1256)

## Game icons

The application list uses built-in category symbols. The window stands for game platforms and FACEIT, the gamepad for games, the tiles for desktop tools and the speech bubble for voice chat. The gamepad also appears in the game resolution list. The symbols are built into the launcher.
