# Contributing

This guide explains how to build and test the FFX Screen Reader, and which rules a change must follow. Players should read the [player guide](Docs/controls.md) instead.

## Repository layout

- `src/proxy`: the x86 `dinput8.dll` proxy, the build entry point and the guarded deployment scripts.
- `src/native`: the screen reader itself, in C++. Its fixtures are in `src/native/tests`.
- `src/launcher`: speech for the original game launcher, through a C++/CLI adapter.
- `src/installer`: the C# Windows installer that players run.
- `src/speech`: PRISM dependency scripts.
- `src/navigation`, `src/minigames`, `src/puzzles`: offline data tools. They do not ship.
- `Docs/Scripts`: reverse-engineering and offline analysis scripts. They do not ship.
- `Docs/adr`: architecture decision records.

## Set up and build

Use the [build-from-source instructions](README.md#building-from-source) to
install the Windows x86 toolchain and fetch the locked MinHook and SDL3 inputs.
The shared development environment can supply those dependencies too. See the
[developer build and CI procedure](Docs/release.md#developer-build-and-ci).

From Command Prompt at the repository root, stage the release build.

```bat
src\proxy\build_dinput8.bat --release
```

The build uses the shared resource limits and stages files in `install\native`.
Ordinary builds stage by default. `--no-deploy` also stages only. Developer
deployment requires the guarded deploy script or the explicit `--deploy` flag
after verification. `--release` and `--test-build` exclude the developer utilities.

### Opt-in FFX-2 startup

Add `--ffx2` to the proxy build to enable English startup and keyboard
speech settings on the verified FFX-2 executable. For example, run
`src\proxy\build_dinput8.bat --release --ffx2 --no-deploy`. The default
build keeps the FFX and Will readers. `--ffx2-experimental` currently enables
the same foundation. These switches stage in `install/native-x2` and reject
`--deploy`. The normal FFX/Will installer and staging are independent.
FFX-2 main story and Last Mission share the FFX-2 settings file and have
separate reader and release milestones. Both are planned for full public
support once their applicable gameplay and ordinary installation are ready.

F8 opens speech settings. Use Up and Down to move, Enter to open a submenu,
Left and Right to change a setting, I for its description and Escape to
return. F8 closes settings. In the opt-in build F8 is available at the
interactive title, in the controllable main-story field, and in the supported
top and system menus. Ctrl+Shift+F12 toggles the mod.

With English game text, the title reader speaks New Game, Load Game, and New
Game Plus when cleared save data makes it available. Last Mission has title
speech. In the main story, the mod speaks top menu focus, and F11 repeats the
row with the game's help line. The main-story HD Remaster system menu has
focus, open and close speech. The main-story Config submenu speaks "Label:
Value. Help" on entry and row moves, and "Value. Help" when a setting changes.
In main-story shops, the Buy and Sell lists speak the item, price, owned
count and help line, the quantity window speaks the amount and total, and the
shop's capacity and insufficient-gil messages are spoken. The main-story Items
menu speaks the focused item with its count, an accessory's stock, a field
ability's MP cost or a key item, then the help line; an empty accessory list
says "No accessories." The shared command bar (Items Use/Sort/Key Items and
the shop Buy/Sell/Done and Sell category bars) speaks the focused command and
its help. The Abilities menu speaks the focused dressphere slot or ability
with "Learning", "Master" or its AP, and the learning message. Garment Grids,
Dresspheres, the grid nodes, Equip and its pickers, and the Garment Grid
questions speak the focused row, node or choice; Equip adds the status
panel's stats and abilities. The character selector speaks the character with
dressphere, level, HP and MP, and the Creature ability list speaks each slot.
In main-story battles, the reader speaks party readiness, command and target
focus, executed actions, damage and healing, known status changes, Spherechange,
and game over. T, H and O review the current command, HP and MP, and ATB.
Shift+H and Shift+O review the displayed party rows. Shift+T reports when no
turn order is displayed. Results speak the opening EXP, gil and earned AP.
Review awards with I, the arrows, comma or period. F7 toggles Autodetail for
command help and automatic loot speech.
Field dialogue speaks each new page once, with a colon after a leading
speaker, then the focused choice; T repeats the open page. Numeric entry
speaks the value and each moved digit.
Mission Select, other submenus, other gameplay and Last Mission tower
readers are separate development milestones.

### FFX-2 main-story field navigation

On an ordinary controllable field, Grave reads the number of destinations
and the first row. Left and Right Bracket select a destination. Hold Shift
with either bracket to change category. P repeats the selected name,
distance, and bearing. U toggles Hide unreachable destinations. G reads gil.
M repeats the area name, which also speaks on arrival. Shift+M reads X, Y,
Z and field heading. These are the US keyboard key names.

Backslash reads the route to the selected destination. Start with Auto walk
off in F8, Navigation. Enable it there to walk supported routes with
Backslash. Press Backslash again or give native movement input to stop.
Jump, climb and other manual approaches keep their spoken action. F6 toggles
the beacon. F8, Navigation audio controls wall tones, arrival and previews.
F8, Miscellaneous has Menu indexing.

The Celsius elevator speaks the focused floor or Cancel. Menu indexing adds
the row position. Check each floor from the corresponding native menu.
The Deck elevator is a direct trip to Bridge. Chapter field bindings and
Floating Ruins route checks can be replayed offline with
`src\native\tests\run_tests.bat --ffx2-navigation` and the focused scripts
under `src\native\tests`. The archive replays take a local
`FFX2_Data.vbf` path and read it without modifying the install. The Floating
Ruins replay also takes the path to the compiled `ffx2_nav.exe` fixture.

## Test

Run the same public native checks as Windows CI from Command Prompt.

```bat
python tools\run-build.py -- cmd.exe /d /c call src\native\tests\run_tests.bat --public
```

The native suite includes synthetic X-2 startup, input and settings checks.
Use `src\native\tests\run_tests.bat --ffx2` to run just those fixtures.

Run the public installer checks from PowerShell.

```powershell
.\src\installer\tests\run_tests.ps1 -Public
```

Full local suites need external game-derived evidence or the locked PRISM
runtime. Omit the public flags for those suites. Native suites can also be
run individually with selectors such as `--readers`, `--abi` or `--threading`.
Keep game-derived evidence outside the Git tree. The fixtures use controlled
inputs. Gameplay confirmation is separate.

Standalone setup and the game payload are separate release artifacts. See
the [release procedure](Docs/release.md) for packaging and verification.

## Rules for changes

- Follow the [non-blocking hook contract](Docs/adr/0002-non-blocking-hook-contract.md). Code that runs on a game thread must not wait for locks, queues, file I/O, sleeps or other threads.
- Add production behavior to the native reader only. See [native-only runtime](Docs/adr/0001-native-only-runtime.md).
- Send speech and braille through the PRISM adapter. See [PRISM speech backend](Docs/adr/0003-prism-speech-backend.md).
- Do not commit game files, decompiled game code, tester logs, or PRISM or SDL binaries.

## Documentation

- `README.md`: player overview, installation and known issues.
- `Docs/controls.md`: the player guide.
- `CHANGELOG.md`: release history.
- `Docs/features/index.md`: the current feature map, with links to each subsystem.
- `Docs/gameArchitecture.md`: reverse-engineering reference for the game.
- [Debugging record](Docs/debug.md): prior failures, diagnosis and verification.
  Search it for the affected feature or symptom.
- `Docs/release.md`: the release procedure.
- `Docs/adr`: why the main design choices were made.

To record a new design decision, copy the format of an existing ADR in `Docs/adr`. Give it the next number.

## Report a problem

The [README](README.md) lists what a problem report needs.
