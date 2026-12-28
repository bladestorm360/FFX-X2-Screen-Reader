# FFX Screen Reader — 1.0.4

The FFX Screen Reader makes Final Fantasy X HD Remaster on Steam accessible with spoken menus, dialogue, battles, field navigation, puzzle guidance and optional assistance.

FFX-2 and Last Mission support are not included.

The Windows setup gets the mod, README, required x86 PRISM runtime and notices from GitHub. Updates preserve accessibility settings and the mod safe list.

See the [player guide](https://github.com/bladestorm360/FFX-X2-Screen-Reader/blob/master/Docs/controls.md) for controls and features, and the [changelog](https://github.com/bladestorm360/FFX-X2-Screen-Reader/blob/master/CHANGELOG.md) for release history.

## Getting started

After the opening notices, press the spoken keyboard advance key (B in the tested mapping) or controller Menu/Start to reach the title menu.

- **F8:** open accessibility settings during play. Choose **Help** to hear the menu controls and shortcuts for the current game screen.
- **F7:** toggle Autodetail.
- **Ctrl+Shift+F12:** toggle the screen reader mod on or off. The mod starts on
  each launch. When off, speech, cues and assistance stop, and normal keys pass
  to the game. Turning it on announces **Screen reader mod on** and re-reads
  the current supported state without replaying a backlog. Turning it off says
  **Screen reader mod off**. The toggle listener also works in FFX-2, but FFX-2
  screen reading is not supported.
- **I:** read available native descriptions.

Optional assistance settings default Off unless the guide says otherwise.

Features include:

- Battle review and speech, with HP/MP read as each screen shows them.
- Field destinations and routes, with optional Auto walk.
- Cloister of Trials guides and solvers.
- Sphere Grid guidance.
- Accessible support for selected minigames.

Four independent preparation options assist Calm Lands Chocobo training, the Remiem race, either butterfly course, and Blitzball. They default Off and retain the game's normal result and reward flow.

## Installation

1. Download [InstallFFXScreenReader.exe](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/download/v1.0.3/InstallFFXScreenReader.exe). Keep this online setup for future updates. If you use version 1.0.2 or earlier, download this new setup once.
2. Close the game and launcher, run setup, and check the selected game folder. Use **Browse** if needed.
3. If setup detects an old launch redirect, choose **Repair launch redirection**, review and confirm its listed changes, and save the backup.
4. Choose **Install** to check the latest stable GitHub release. Setup downloads the payload for a fresh install or when a newer version is available. A current installation only checks release information. An internet connection is required.
5. Wait for **Installation complete**, close setup, start your screen reader and launch through Steam.

The installer checks supported original game files and preserves settings, saves and unrelated launcher XML. It backs up and removes unlisted DLL and ASI mods and known legacy screen reader files.

File backups are stored in `FFX_SR_Install_Backups`.
The installed guide is `FFX_SR_README.txt` in the game folder.

If FFX crashes before the title on a Windows computer without a mouse, turn
on **Mouse Keys** under **Settings → Accessibility → Mouse**, then try again.
You only need to enable the setting. [Startup troubleshooting](https://github.com/bladestorm360/FFX-X2-Screen-Reader/issues/69)

Select the game folder and press **Alt+L** before choosing Install to open **Mod safe list**. Choose **Add files** and select each DLL or ASI file the mod uses, including its loader and plugins. Choose **Save**. Setup remembers these paths for that game folder across GitHub updates. To stop protecting a file, select it in the list, choose **Remove selected**, and save.

Original game files, required legacy cleanup files and the screen reader's own paths are reserved. A third-party loader that uses the root `dinput8.dll` needs a different supported loading method to coexist. Install or reinstall unlisted mods afterward.

Normal installation does not edit registry values. Optional launch repair requires confirmation and saves a verified XML backup.

- **Restore launch backup:** undo a launch repair.
- **Check launch redirection:** check without making changes.

If setup reports a missing or modified original file, use Steam **Properties > Installed Files > Verify integrity of game files**.

If Steam reports a missing executable while no redirect is found, clear this game's custom Launch Options.

No manual DLL copying is needed.

If Windows Security blocks the download, stop and report the threat name and affected filename from Protection history when available. Do not add an antivirus exclusion or disable protection. The release process checks the exact setup, payload ZIP and DLLs with Defender before publication.

The launcher now speaks arrow-selected choices in all eight native launcher languages. Its labels follow the artwork and current native language; native settings controls keep their own accessibility. To change the game language itself, use its settings file under `Documents\SQUARE ENIX` and restart.

## Known issues and coverage

Version 1.0.4 updates Cloister guidance, field routes, battle indexing, Monster Arena capture speech, airship menus, dialogue, and controller help. The contributor checked selected scenarios in game. Gameplay confirmation of the integrated build remains pending. See the [changelog](https://github.com/bladestorm360/FFX-X2-Screen-Reader/blob/master/CHANGELOG.md) for the full list.
- The Free Search Y coordinate remains unresolved or deferred.
- Free Search audio restoration still needs confirmation through both menu paths.
- Stone Gaze and related debuff speech, Cid tracking, the four new minigame assists, October 21 battle prompts and HP/MP repairs are implemented and offline verified. Fresh gameplay confirmation for these changes is pending.
- The intermittent field freeze remains unresolved.
- The reported Windows Application Control block for `magic_0260.dll` remains unresolved.
- Other minigames and side activities are incomplete.
- Full mod UI localization and HRTF coverage remain incomplete.
- FFX-2 and Last Mission support are not included.

## Building from source

Install Visual Studio 2022 or later with the C++ desktop workload, x86 tools,
C++/CLI support and CMake. Install the .NET Framework 4.8 SDK to supply
the x86 `MSCOREE.lib` for the launcher. It is available in [Visual Studio
Installer](https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-community)
or in [Microsoft's .NET Framework 4.8 Developer Pack](https://dotnet.microsoft.com/en-us/download/dotnet-framework/net48).

Python 3 must be on PATH. From a fresh clone, run
`.\tools\fetch_deps.ps1` in PowerShell to verify and unpack the locked MinHook and
SDL3 downloads. Then run the build in Command Prompt from the repository root.

```bat
src\proxy\build_dinput8.bat --release
```

The bounded build stages files in `install\native`. Building the standalone
setup needs only the pinned stock inventories in this repository. Preparing a
release payload requires the locked PRISM runtime. To preview a developer deployment destination,
run `src\proxy\deploy.bat --dry-run`. Set `FFX_GAME_DIR` to select a specific
installation. After the applicable verification, use the guarded deploy command
or explicitly pass `--deploy` to build and then deploy.

Windows CI builds the release profile and runs the public native and installer
checks. From Command Prompt, run
`python tools\run-build.py -- cmd.exe /d /c call src\native\tests\run_tests.bat --public`.
In PowerShell, run `.\src\installer\tests\run_tests.ps1 -Public`.
Full local suites omit the public flags and require the
external game-derived fixtures or locked PRISM runtime. See the
[developer build and release procedure](https://github.com/bladestorm360/FFX-X2-Screen-Reader/blob/master/Docs/release.md#developer-build-and-ci).

See the [contributor guide](CONTRIBUTING.md) for the source layout and test procedures.

## Credits

- PRISM.
- NV Access NVDA Controller Client.
- [MinHook](https://github.com/TsudaKageyu/minhook).
- [SDL](https://libsdl.org).
- [Grayfox96's Sphere Grid viewer](https://github.com/Grayfox96/FFX-Sphere-Grid-viewer), with layouts extracted using Karifean's FFXDataParser.
- Controller and navigation-sound design draw on the user's Bravely Default mod.
- Settings design draws on the user's FF12 mod.
- Paul Lemm (Sephiroth101), for the Blitzball worker-discovery and foreground-context fixes in [PR #1](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/1).

See [dependency notices](https://github.com/bladestorm360/FFX-X2-Screen-Reader/blob/master/src/native/DEPENDENCIES.md).

Source: [GitHub](https://github.com/bladestorm360/FFX-X2-Screen-Reader).

Download the [latest FFX Screen Reader release](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/latest).

For a problem report, include:

- Release version.
- Location in the game.
- Control used.
- Expected and actual behavior.
- `FFX_SR_Native.log` or `FFX_Launcher_SR.log` from the game folder.
