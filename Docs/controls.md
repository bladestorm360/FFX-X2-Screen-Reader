# FFX player guide — 1.0.1

This is the full control reference for the 1.0.1 release of the native FFX reader. See the [README](../README.md) for installation and a concise release overview, and the [changelog](../CHANGELOG.md) for release history.

## Launcher setup

The release installer includes the locked x86 PRISM 0.18.3 runtime, required licenses/notices and SDL3. It verifies a matching existing runtime read-only, backs up/removes Tolk and preserves saved settings.

Launcher choices are spoken with Up/Down or Left/Right navigation in all eight native launcher languages. Labels follow the artwork and current language, including after changing language in native settings. Enter/Space activates the selected item; native settings and credits dialogs retain their own controls and screen-reader support.

Close the game and launcher and run **InstallFFXScreenReader.exe**. Select the detected installation or use **Browse**. If setup reports a previous launch redirect, choose **Repair launch redirection**, review and confirm the listed changes, and save the backup. Choose **Install** to check the latest stable GitHub release. Setup downloads a payload for a fresh install or a newer version. Keep the same setup for future updates. Find `FFX_SR_README.txt` in the game folder.

Setup verifies original game files and preserves settings, saves and unrelated launcher XML. Press **Alt+L** for **Mod safe list** to protect selected DLL and ASI paths across installs and updates. Setup backs up and removes unlisted DLL and ASI mods and old Frida files. File backups are in `FFX_SR_Install_Backups`. Optional repair removes only the listed FFX `Debugger` launch values after confirmation. **Restore launch backup** reverses it. **Check launch redirection** is read-only. The [README](../README.md#installation) includes missing-file repair and Steam Launch Options instructions.
### Development builds

In a local development build, **Shift+F1 in the field** opens the utility
console. Type a command and press Enter to run it and return to the game;
Escape returns without running a command. Plain F1 keeps its existing controls
and F12 is available to NVDA. Shift+F1 stays consumed if the console cannot open,
its queue is full, or focus changes before F1 is released. Release and
`--test-build` exclude this console.
Battle, menu and map transitions cancel a stale console session and return
focus to the game if the console still owns it.

The six trial commands are `warp besaid`, `warp kilika`, `warp djose`,
`warp macalania`, `warp bevelle` and `warp zanarkand`. Open the console with
Shift+F1 in the field, enter one command and press Enter. These use the trial
chambers, rather than the temple exteriors, and preserve story progress.
Close game dialogue before issuing a warp command.

For pathfinding tests, `warp 82 0` goes to the Djose Temple exterior, entrance 0.
`warp djose` goes directly to its Cloister of Trials, room 214.
`warps djose` lists Djose rooms and their valid entrances.
For the six Baaj seals, `warp 196 0` goes directly to Ruins — Antechamber and preserves progression. The development console is excluded from the packaged release. [Implementation and checks](features/runtime/console_f1_20261020.md).

## Language

To change the game language itself, find its settings file under
`Documents\SQUARE ENIX` in the FFX / FFX-2 HD Remaster subfolder. Change the
language value from lowercase `jp` to lowercase `en`, save, and restart the game.
This is optional for launcher accessibility; launcher speech follows the native
launcher language setting.

## Keys

### Game Controls

Keyboard controls use the game's bindings. SDL controller controls pass through
the game's native bindings; View/Select is reserved to arm a mod command.

Left stick or arrow keys: movement and menu navigation

The configured Confirm action (Enter in the tested setup): interact or confirm.
Trial pedestal pushing uses the configured walk/push action (Space in the tested setup).

B button or Escape: cancel

Triangle or the configured menu key: open the field menu

### Mod Controls

**Ctrl+Shift+F12** toggles the whole screen reader mod. It starts on each
launch. When off, speech, cues and assistance stop, and normal keys pass to the
game. Turning it on announces **Screen reader mod on** and re-reads the current
supported state without replaying a backlog; turning it off says **Screen reader
mod off**. The toggle listener also works in FFX-2, where screen reading remains
unsupported.

After turning the mod back on, script-dependent navigation and puzzle helpers
wait for a newly observed resource load. Cross a normal area boundary with the
mod on to restore those helpers. Menu, dialogue and battle state are read from
their current native screen; old allocation receipts are never reused.

**F8** opens the spoken accessibility menu. Speech is the first row, followed by
Speech options, Navigation audio, Navigation, Miscellaneous, Help and Close.
Up/Down select, Left/Right change settings, Right or Enter opens a submenu,
Enter/Space activates, and I describes. Escape or Back returns to the same
parent row; Escape in the main menu closes it. Home/End select the first/last
row of the current menu. Settings save automatically in `FFXAccessibility.ini`.

Choose **F8 > Help** with Enter or controller A to hear the mod menu controls
followed by shortcuts for the game screen underneath. **Shift+Slash** (the
question-mark key on a US layout) reads shortcuts for the frontmost screen,
including the open F8 menu, Sphere Grid planners and Wakka's reel picker.
The shortcut is available when the layout uses that chord for a question mark
and Slash is free in both native keyboard binding slots. It leaves text entry
to the game. Use the Help row with any keyboard layout or a controller.

Overdrive auto-success, Lightning auto-dodge and Jecht Shot auto-success default
**Off** for fresh/unset preferences. Installer updates preserve your settings
file, and valid saved On or Off values override new defaults. Cues are independent.

After the opening notices, a short mod instruction names the keyboard advance
control (B in the tested mapping), or Start/Menu when using a controller. Press
it for the title menu, or let the intro play. On the title screen, opening
F8 keeps the demo from starting while you browse settings. The usual idle
countdown resumes when you close F8.
The initial autosave warning is also spoken using the game's localized text.
In Escape, I reads the displayed help for the highlighted option. Help menu names
speak. In Tab > Help, information pages are text buffers: arrow keys review
each native text line, and Autodetail reads the body when the page opens. Genuine
Help menu/page links keep their native arrows. I still reads the whole page;
comma/period also review lines. **Shift+I** reads actively displayed footer
controls, or "No controls displayed." Footer controls are excluded from I,
arrow review and Autodetail. Menu prompts precede initial focus; unavailable
characters say Unknown character. F7 toggles Autodetail.

- **Navigation audio:** beacon, wall and arrival sounds, their volumes, wall
  range, race pickup cues, Jecht Shot cues, Lightning warning and sound previews.
- **Navigation:** Auto walk, Speak auto walk path, Hide unreachable destinations and Partial steps.
- **Miscellaneous:** Autodetail, Automatically read extra info, voiced dialogue output, combat detail, Menu indexing, Overdrive assistance, Overdrive cues, Jecht Shot auto-success, Lightning auto dodge, Chocobo training auto-success, Remiem race auto-success, Butterfly hunt auto-success and Blitzball auto-win. Extra info and the four minigame assists default Off. Controller bindings and supported Cloister of Trials controls are submenus here.

### Optional minigame completion assistance

Four independent saved options are in **F8 > Miscellaneous**, using the keyboard or controller menu. Each defaults **Off**, appears only in its preparation context, and uses the existing menu controls. No new field F-key is assigned. Off leaves the activity manual; existing cues and controls remain independent.

- **Chocobo training auto-success:** On the Calm Lands South preparation map, enable before starting. Completes whichever of the four courses you start, including Catcher with its perfect-time result. Confirm the normal results/reward dialogue.
- **Remiem race auto-success:** Enable before starting. First completion uses native victory; later completions take the next unearned chest prize tier from one through five. After all tiers are earned, repeat completion uses the native five-chest result.
- **Butterfly hunt auto-success:** Enable on either Makalania course before starting. Supplies seven pickups for the current course and story phase; the normal timer and cleanup continue. Open the resulting chest yourself.
- **Blitzball auto-win:** Enable at team setup or during the match. The first qualified live match-clock tick triggers the native player win regardless of who takes possession. No player Action Commands choice is needed. Setup alone never completes a match. The game retains its normal results and prizes.
- **Equipment capacity exceeded:** The native Keep/Discard lists, selected equipment and warnings are read. Use the game's normal controls to choose what to keep or discard. I reads selected modifiers; Autodetail reads them automatically when enabled.

All four retain native prompts, progression flags and rewards. Implementation and offline verification are complete; fresh gameplay confirmation is pending. See the [implementation and evidence record](features/puzzles/minigame_completion_20261020.md).
The **Voiced dialogue output** row cycles **Suppress** (default), **Braille only**,
and **Speak anyway**, and saves immediately. It applies to dialogue during audible
native voice or movie-dialogue playback; unvoiced, paused, muted or failed audio uses normal speech.
Movie suppression follows audible soundtrack playback, including background music.
Braille only sends no synthesized speech, including when no display is available.
Ordinary field F1–F5 and F9–F12 pass to the game; F6–F8 remain mod controls.

F11 reads puzzle guidance in supported Cloister, Via, and Gagazet guide contexts.
In native menus, battle, or the Escape menu, it repeats the current speech.
Ordinary field F11 is passed through to the game. Shift+F11 there says
"No puzzle guide for this area." unless the game uses F11. **F9/F10** select the
previous/next step only while a supported guide is active; Shift+F11 reads the
step inferred from game state when identifiable.

Press plain **L** to repeat the most recent game or navigation announcement on
the field, in battle, or in a game or mod menu. This interrupts current speech.
Repeat history excludes F8 announcements and contextual Help. A replay can
include dialogue whose usual mod speech was suppressed during game voice playback.
The shortcut is available when both native binding slots leave L free. Modified
presses and text entry keep their usual input handling. Localized Help lists L
when it's available. **F11** still follows the context above.

In Zanarkand, interact with a pattern display and let its animation finish.
Autodetail reads the displayed glyphs. To review them, use **F8 > Miscellaneous >
Cloister of Trials > Review displayed glyph sequence**. Up/Down select a glyph;
I reads the sequence. Each name includes its floor-panel number, shape and
colour, matching the navigation target and manual guide.

Gagazet's Submerged Passage offers **F8 > Miscellaneous >
Gagazet cave puzzles** while the puzzle context is active. **Gagazet puzzle
auto-success** defaults Off; **Gagazet puzzle cues** defaults On. The submenu
reads instructions, the selected opening and native completion status. During
the target throw, listen through a couple of passes of the targeting beep. It
marks when both gaps align. Begin throwing before the beep so the ball arrives
during alignment; do not press exactly on the beep. No calibration throw is
required. In the swimmer puzzle, Rikku uses the green right
opening, Tidus the blue left opening, and Wakka the remaining lower red opening.
A partly chosen wrong Rikku opening may
require Back and re-entry. F11 reads the current puzzle step; Shift+F11 uses
the existing inferred-step guidance. Both puzzles and their controls are confirmed in the 0.5.7 release.

**T** repeats the current dialogue page while its window or event is active.
It uses dialogue text independently of other mod announcements and expires
when dialogue closes. Native TK Al Bhed glyphs follow collected Primers.
**Menu indexing** defaults Off in F8 > Miscellaneous. It also reads the
position in field Items, Key Items, Abilities, equipment, Customize and
Overdrive lists that expose a native count. In battle it also reads the position in Item, Use, Mix, Skill,
Special, Black Magic, White Magic, Overdrive, Summon, Weapon, Armor and party
Change lists. The main command bar and Gil amounts are not indexed. An empty cell beyond the final
item says “Empty” without a position. Empty cells clear the previous item’s
description on **I** and Autodetail.

Greyed-out rows in field Items and Abilities and supported battle command
lists include “Unavailable” as you browse.
**F8 > Miscellaneous > Unavailable cue** defaults Off. Turn it On to
hear “Unavailable” when the Items or Abilities grid or a supported battle menu
rejects an action. The row labels and the cue follow the game's UI language.

The post-game audio drama also reads its localized timed captions. Choose its
output mode in FFX's F8 menu before opening the audio drama; the saved setting
applies to both executables. Live movie/caption speech and braille acceptance
remains pending.

**F6** toggles the audio beacon on the field and opens node-number entry in the Sphere Grid; **F7** toggles Autodetail, which also appears in
the settings menu and reads available native descriptions on highlight. F8 opens
accessibility settings. F1–F5 run their documented mod functions only in supported
Sphere Grid or minigame contexts. F12 remains available to NVDA outside modal mod
UI. Beacon and wall tones default off. Enable them in
F8. Enabling the beacon starts guidance for the selected reachable destination;
Backslash also reads the route. Wall tones indicate nearby floor boundaries relative to
the camera. Audio previews are available in F8.

Controller defaults use Xbox button names:

| Context | Control | Action |
|---|---|---|
| Field | D-pad Left / Right | Previous / next destination |
| Field | D-pad Up / Down | Previous / next category |
| Field | Right trigger | Read the turn-by-turn route |
| Field | L3 | Toggle beacon |
| Field | R3 | Toggle unreachable filter |
| After View/Select, field | X | Current gil |
| After View/Select, field | Y | Current map name |
| After View/Select, field | A / B | Previous / next trial step |
| After View/Select, supported field puzzle | L1 / LB | Read selected puzzle guidance, like F11 |
| After View/Select, battle | X | Active character or aeon's HP, MP and status |
| After View/Select, battle | Y / Triangle | Active character or aeon's Overdrive meter |
| After View/Select | Start | Accessibility settings |
| Native menus, shops or battle menu | Right stick Up | Highlighted description |

View/Select arms one mod command. Release controls after a command, closing
settings or returning focus. In accessibility settings, D-pad navigates,
A confirms, B returns, X or right stick Up describes, and LB/RB select first/last.
F8 > Miscellaneous > Controller bindings supports buttons, triggers and stick gestures;
occupied bindings swap. This layout replaces the earlier controller defaults.
L1/LB guidance is a fallback only when that control has no active saved mod
assignment. It is available in supported Cloister, Via and Gagazet guide contexts.
Release View/Select before pressing L1/LB; holding L1/LB does not repeat.
The left stick continues native field movement; D-pad retains native menu and
battle navigation. Shoulders retain the game's controls, including character
switching in the Sphere Grid.

**F8 > Miscellaneous > Speech backend** selects **Automatic** or an available
PRISM backend. Polish text is recognized on Automatic; a Polish override is
also available.

Controller button presses and deliberate stick/trigger movement interrupt
speech in the same way as keyboard actions. This includes native menu movement
and character-status queries during battle. Holding a control does not keep
silencing speech. New selection and detail lines retain their queue order.

In a supported Cloister, Via, or Gagazet guide context, **F9** selects the
previous step, **F10** selects the next, and **Shift+F10** reads the selected step.
**Shift+F11** reads the step
inferred from verified game state; if that state cannot identify an exact step,
it says so. Manual selection stays independent of native completion. The F8
Cloister submenu provides Read Path and the opt-in trial solver. Guide target
names match the pathfinder, which marks temporarily disabled controls as inactive.

In Besaid, Shift+F11 can return to the pedestal insertion or a known sphere
pickup when you undo it. In the opening sequences of Kilika and Djose, it
uses the held sphere and recess contents to recover a placement or pickup.
When the script clears a door recess as part of opening a passage, the guide
uses the next known checkpoint or reports that it cannot identify an exact step.

Zanarkand selects separate solver and guide paths from the game's current visit.
On the first visit, solving opens the normal trial gate and stops. Take the
native exit to continue the boss sequence. On the later return, solving collects
the Destruction Sphere treasure and keeps you in the trial. The return objective
stays locked until the game unlocks it; guide steps cannot cross between visits.

#### Airship Search map

Y is reported static; its purpose and movement control are deferred for investigation.
X and Z update correctly with M.

During native Airship Search, **M** reads displayed X/Y/Z. Elsewhere, M reads the
field map name. **View/Select then Y** reads the same Search coordinates.

Turn **F8 > Navigation > Enable hidden destinations for airship map** On (it
defaults Off), then press **Shift+M** during Free Search to open the six-destination
picker. The shortcut is accepted only in the current native Search context. On a
controller, open the same picker with
**View/Select then Start > Navigation > Hidden destinations for airship map**.
Up/Down selects; Home/End selects the first/last item. Enter/Space applies,
Escape cancels. Controller D-pad and LB/RB browse; A applies and B cancels.
Native movement or Cancel stops assisted cursor motion. The picker provides no
password list. User testing confirms the destination list reads and password
entry works. Selecting a native destination reads **Proceed?** followed by its
focused **Yes** or **No**, even while the destination list remains visible underneath.
The October20 source repairs Free Search audio lifetime and toggle behavior,
removes the blanket mute, and restores previews and independent events. Audible
behavior through both actual menu routes remains unconfirmed.

#### Battle

**T** — announce whose turn it is (the character whose menu is currently
active).

**H** — announce the current turn owner's HP, MP and status, including an active aeon.
H is silent outside battle and when no character turn is active.

H reads current HP and current MP, matching the default battle panel.

**O** — announce the current turn owner's Overdrive bar percentage, including an
active aeon. No active player turn means silence. The existing Sphere Grid O
orientation command retains its separate context.

**Shift+T** or **right stick right** — read only accepted, clipped CTB icons
that are currently visible, in top-to-bottom order. Repeated turns are kept.
Enemy icons use their displayed letter equivalent (for example, **Enemy A**);
generic Aeon icons say **Aeon**, and a hidden portrait says **Unknown**.

**O** or **View/Select then Y/Triangle** reads the active character's Overdrive
percentage. **Shift+O** or **right stick left** reads only Overdrive meters
actually drawn on the HUD and may report that none are visible. Battle consumes
all right-stick axes. A saved battle command keeps its assigned face: if Y is
occupied, the active meter uses the first free face in Y, A, B, X order.
Field map, Grid planners and open mod-menu controls retain their contexts.

**Shift+H** or **right stick down** reads all currently visible character or aeon
HP/MP panels in HUD order. It reads the displayed values, including maxima only
where drawn, and excludes empty slots, reserve characters, clipped numbers and
status-only pages. **H** continues to read the active turn owner's HP/MP/status.

In the battle **Change** list, highlighting a character automatically reads their
name, current HP and current MP. This works with Autodetail and combat detail Off.
I repeats those highlighted vitals; H continues to read the current turn owner.
HP and MP read as the current numbers the rows draw, such as **HP 321, MP 9**.
Summon rows read the same way. The Change rows do not draw maximum HP or MP, an
HP bar or status-effect labels; the bar on each row is the Overdrive gauge.
H reads the current HP and MP that the default battle panel draws, such as
**Tidus HP 100 MP 17**, followed by status. No percentage is added.

When selecting a party target in battle, a command such as Potion reads the
target's HP, and a command such as Ether reads the target's MP. The preview
follows the active target window's action on each turn.
The target preview adds harmful statuses from the party status list or the
highlighted enemy's visible Sensor or Scan pane. A visible overhead Doom
countdown can also be heard without Sensor. **H** reads the turn owner's full
status. **Shift+H** reads the party numbers shown in the HUD. The game displays
party status labels on a separate HUD page.

When the game reveals **Sensor** information for a highlighted enemy, its
exact current and maximum HP are read directly. Without Sensor the game draws no
enemy HP, so only the enemy name and any shown details are read. **Ctrl+Left** selects the first
information line, **Ctrl+Up/Down** browse elemental weaknesses, absorption,
nullification, resistance, status icons and the monster description;
**Ctrl+Right** selects and reads the last line. **View/Select then D-pad** provides the same review
on a controller. Enemy highlight assembles the buffer; reading keys browse that
snapshot. The buffer expires when that target or its pane closes.

In **F8 > Miscellaneous**, **Overdrive auto-success** defaults **Off** and supports Tidus, all four
Auron button combinations, Lulu and Wakka. Attack Reels automatically selects
three double-hit attack icons for **12 hits**. For Element, Status and Aurochs
Reels, the sequence
and countdown pause while you choose a valid match. **Up/Down** browse, **Home/End**
or **Left/Right** select the first/last choice, and **Enter/Space** applies it.
**Escape** returns to manual reels for that cast. On a controller, use the
**D-pad**, **A** to apply, or **B** to cancel. **I** reads these controls. Choices
use the game's names: Element Reels offers Fire Shot, Ice Shot, Water Shot and
Thunder Shot; Status Reels offers Havoc Shot,
Time Shot and Break Shot. Aurochs Reels offers all eight: Fire Shot, Ice Shot,
Water Shot, Thunder Shot, Havoc Shot, Time Shot, Break Shot and Aurochs Shot.
Attack Reels is the only Wakka reel that applies its result immediately.
These choices match all three icons and use the game's
all-enemy result. Only matches present on all three native reels are offered.

### FFX Jecht Shot practice

During either of the two S.S. Winno Jecht Shot practice sequences, **Jecht Shot
auto-success** in **F8 > Miscellaneous** defaults **Off**. Turn it **On** to
complete all four original practice button loops, including the centered
Confirm-only prompt, and timed memory prompts
automatically. The game retains its own scoring and learning behavior. Explanation
pages still require you to press Confirm manually.
Timed auto-success waits about 750 ms before answering and between answers.
It stops when the game's own score reaches eleven, then lets the original
round finish. Timing scales to the original round's progress so accelerated
play can still finish. All eleven answers fit within about8.5 seconds in the
offline full-round checks, leaving roughly1.5 seconds of the normal round.
Each admitted prompt supplies one consistent response to all of its input
checks; centered prompts cannot cancel their own second Confirm check.
The original round lasts about ten seconds at normal speed and requires at
least eleven successful inputs. Each memory remains pending until answered or
the round ends; there is no separate half-second deadline per memory.

For manual practice, a diagonal needs both directions together. For example,
**Up Right C** means hold Up and Right, then press C while holding both.
Practice prompts and timed cues speak just the required control names.
Follow the spoken Confirm key if yours is configured differently.

With auto-success **Off**, **Jecht Shot cues** in **F8 > Navigation audio**
defaults **On**. During real timed play, a beep accompanies speech of each visible memory prompt's
configured direction and Confirm control. Continue using the simultaneous controls
shown by the game; when the memory prompt is centered, press Confirm alone. With
cues **Off**, no Jecht Shot cue beep or prompt speech is provided. No separate
hotkey is needed. Manual prompts, auto-success, the centered tutorial repair and eleven-answer pacing are confirmed in gameplay.
With auto-success **On**, manual control-cue speech and beeps are silent.
Turn auto-success **Off** to test the spoken control prompts.

Manual cues follow the original visible prompts without tutorial-phase filtering.
Repeated identical prompts still speak each time.
Manual cues are submitted at the actual message-show event with no intentional
delay. Two pending memories speak in order so the second does not cut off the
first control cue. Jecht's voiced taunt subtitles follow **Voiced dialogue
output**; their suppression does not suppress the control cues. Taunt suppression and audible manual control prompts are confirmed in gameplay.

For Auron, including Banishing Blade, manual play requires pressing the displayed
buttons one at a time, in order, before the countdown expires. A wrong input
resets progress through the sequence. With auto-success **On**, the mod completes
the sequence automatically and the game continues its normal success animation.
Auron has no match-selection menu. With auto-success **Off** and Overdrive cues
**On**, the mod speaks **Sequence:** followed by the configured keyboard or
controller inputs in order when the move initializes, before its timed input
phase. Each cast reads its own complete sequence. Cues **Off** suppresses it.

Turn auto-success **Off** to play manually. With **Overdrive cues On**, Tidus
gets a short centered beep as his cursor enters the native success zone; press
the game's Confirm action then. Wakka beeps as each selectable icon reaches
the position accepted by Confirm. All of these beeps last **40 milliseconds**.
For Element and Aurochs Reels, the ascending pitches are **Fire, Ice, Water,
Thunder, Havoc, Time, Break, Aurochs**. For Attack Reels, a middle beep is a
single-hit attack icon and a higher beep is a double-hit attack icon. Blanks
are silent. Status Reels uses the
Havoc, Time and Break pitches. Lulu's current cast count is read as it increases
using ordinary stick/button input.

Battle start announces the visible enemy formation by native name and count
when the initial enemies appear. Native opening banners follow in the speech
queue. Battle speech clears when the battle ends or its resource context changes.
Confirmed misses and KOs are spoken alongside damage. AP/Sphere Levels are
read in the first results phase; gil and rewards in the second.
The battle Game Over display announces "Game Over" once when its native effect starts; it adds no prompt or choices.
Buffs and debuffs follow their actual native application events. Cheer, Aim,
Focus, Reflex, Luck and Jinx announce each changed count when that character's
qualified visual effect starts. Capped counts stay silent. Unrecognized
animations retain completion announcements; speech queues alongside damage.

Battle results use two buffers: AP/Sphere Level/Next AP, then gil/current wallet
and items/equipment. Arrows or comma/period review the active phase; I reads the
assembled page on entry. Confirm finishing a rolling counter refreshes its values
without replaying the animation steps. Review keeps its position during a refresh.
The separate equipment-capacity screen retains native navigation.
Earned AP and gil speak regardless of Autodetail. Each character's sphere level
gain speaks once after native counting completes, including a Confirm skip.
Additional per-character statistics and item drops remain in the buffer;
Autodetail On reads the additional details. Earned totals survive the countdown.

**I** — read the help text for the highlighted skill, item, or command.

#### Menus (field, config, title)

**I** — read the available native description for the currently highlighted
menu entry, item, shop item or equipment. N remains a compatibility shortcut.
In equipment shops, I reads selected modifiers/empty slots followed by the
compared character shown in the header. **U** separately reads the visible
comparison pane: character HP/MP and current equipment/abilities. Both keys work
with Autodetail On or Off. **F8 → Miscellaneous → Automatically read extra info**
is directly below Autodetail, defaults Off and controls automatic extra-pane
reading independently. When both are On, modifiers/character precede the extra
pane. No calculated comparison deltas are read.
Autodetail is toggled with F7 or the Autodetail row in F8 settings. Remaining
description coverage is tracked in `Docs/accessibility_upgrade_20261004.md`.

Battle menu cursor, main menu cursor, config menu cursor, new-game settings,
and title screen selection are all read automatically as you move through
them. No hotkey needed.

**Status:** Up/Left and Down/Right review the displayed page's buffer. Comma
and period remain aliases. The statistics page contains its visible header,
Overdrive mode, equipment and eight stats. Auto-Abilities contains its visible
header and displayed abilities. Closing Status restores ordinary game arrows.
For Status opened from the Sphere Grid, **V** cycles five pages. Up/Left or
comma reviews the previous copied line; Down/Right or period reviews the next.
**I** reads available details: on page entry, the full copied page; after
selecting a row, only details actually displayed for it. Empty ability pages say
No learned abilities. Character and Aeon Status use the same active-page buffer.
**F7 Autodetail** Off/On controls
automatic details. Controller mod-mode previous/next detail actions remain
available. Closing the page restores Grid controls.

**Naming/password entry:** highlighted letters and controls are read automatically.
**N** or contextual **F11** reads the same copied entered text. In the native
airship password selector, the readback says **“Password: …”** or **“Password is
empty”**; character and Aeon naming continues to say **“Name: …”**. N resumes
native help; F11 follows its current menu, battle, Escape, guide, or naming
context, and ordinary field F11 passes through. I remains details. F8 -> Speech options ->
Speak punctuation names defaults Off (raw symbols as before). On speaks names
such as asterisk and slash for highlighted punctuation.

Out-of-battle spell and item targeting reads the initially focused character
and the HP or MP shown by the game. All-party targets follow native party order.
HP and MP read as the current and maximum numbers the target list draws, such
as **HP 75/300**. Healing refreshes the same highlighted target.
Equipment selection reads Weapon/Armor and the equipped item.
After successful customization, the updated equipment name is read even when
the cursor stays on that equipment. I reads its updated abilities.

#### Field Exploration

Pathfinder NPCs use concise names from their interaction/script when available,
otherwise a sprite or service role such as Al Bhed, Soldier, Villager or Priest.
Only verified character models enter NPCs. Collectible Al Bhed books are labelled
**Primer**; ordinary readable books remain **Book**. Books and other props enter Objects;
unverified models use Object rather than a guessed person. Events use their
script function or trial role. Selecting a destination does
not generate a full Talk/Interact phrase; native dialogue and prompts are read
through their existing UI events.

Every navigation key refreshes nearby NPCs, shops, save spheres, treasure,
exits and events from the current native state. A collected or disabled
interaction can disappear without a map reload. While you stand still, moving
NPCs keep their browsing order. Selection follows the same native worker.

**` (backtick)** — rescan nearby entities and announce the count.

**]** — cycle to the next entity in the current category and announce it with
distance and direction. With Menu indexing enabled, it includes a position
such as “6 of 10” once consecutive complete field observations agree on the
list and any current Hide unreachable check has finished.

**[** — cycle to the previous entity.

While an entity is selected, walking keeps the list order stable. New entities
append after the existing entries; disappearing entities drop out. Backtick
rescans and sorts by current distance again.

**Shift + ]** — switch to the next category (All → Exit → Event →
Save Sphere → Treasure Chest → Shop → NPC → Object).

**Shift + [** — switch to the previous category.

**P** — re-announce the currently selected entity with distance and direction.

**Backslash** — route into the selected entity's actual interaction zone,
including the reachable side of a counter. Routes use live native collision
and retain short final movements. Route directions speak each turn once:
consecutive legs within 15 degrees of the same heading are read as one distance.
When two turns in a row share a compass word but bend, the bend is named between
them, such as **7 north, bear left, 4 north**.
Once in range,
Backslash says which way to face, such as **Face west**.
North means ahead relative to the camera. With Auto walk off, turn and confirm
manually. With Hide unreachable destinations on, Besaid Cloister targets behind
verified closed gates appear as those gates open. The entry glyph and other
available actions can be selected as the trial progresses. Turning the setting
off shows the full destination list. Listed inactive rows say “currently
inactive.” Repeated inactive rows for the same native object are listed once.
During an active route, a camera cut of more than 45 degrees re-announces the
next leg using the new camera direction. Enable **Camera change cue** in **F8 → Navigation** to hear sudden cuts outside a route. The option defaults Off. Slow camera pans do not repeat guidance.

**Auto walk** in **F8 → Navigation** defaults **Off**. Turn it **On**, select a
destination, then press **Backslash** to walk its current collision route.
The field controller route command (right trigger) also starts walking. Movement input or Escape cancels immediately.
Pressing **Backslash** (or the right trigger) again while walking stops the walk and says **Auto walk stopped**,
without reading the route again.
Screen-reader commands do not cancel it: an arrow, Enter or Escape pressed while
**Insert**, **Numpad Insert** or **Caps Lock** is held is left to the screen reader
until that key is released, and does not steer the character. Dialogue, scripted
scenes, menus, battle, lost focus and a map change stop it; press Backslash
again to start a new walk. When a battle interrupts a walk, Auto walk requests
its route to the same destination on the first native field update after the
battle with player control and no dialogue or menu. Outside battle, movement,
Escape, Backslash/right trigger, destination scans or browsing, guide paths,
and pedestal or airship actions cancel the resume. Starting a new walk or
turning Auto walk off also cancels it. Returning in a different room or more
than two steps from the interruption drops it. A map change after battle end or a missing
destination also drops it. Control taken by an exit or scripted event without
a battle never resumes the walk.
A route can include up to one additional step into an interaction zone when
the floor connects and the approach is clear. Auto walk releases movement at
arrival and faces the target on the next native update. Pedestals use their
existing push position. Confirm the interaction yourself. If the final facing
check fails for an ordinary target, Auto walk says **Auto walk stopped: not in
interaction range**. Backslash reports an inactive destination and reads any
available route for manual movement.
Backslash with a message box open says **Auto walk unavailable while a message
is open**; during a scene it says **Auto walk unavailable during a scene**; and
while a scripted event still holds player control it says **Auto walk
unavailable: the game is controlling the player**. No route is read first.
Blocked routes get bounded recovery attempts and stop if progress stalls.
Unexpected stops and lost routes announce a short reason once. Explicit stops
and scripted control changes stay silent. Map transitions use the map announcement.
The nonblocking swimming controls overlay leaves Auto walk active; actual
dialogue and cutscenes still cancel it.

Passage exits retain stable numbers, including dungeon-floor passages; sorting and temporarily hidden exits do not renumber them.

Release 1.0.1 includes the six Baaj Antechamber seals as navigation destinations. Automatic destruction-sphere collection verifies and retains the corresponding temple prerequisite flag after each native chest completes; all six trials are supported. Besaid sphere collection is gameplay-confirmed. A remote tester still needs to confirm Baaj Ruins unlock through normal gameplay without warps. Zanarkand's flag was already present in the supplied save despite a reported missing sphere.
They activate by walking into the native regions; selecting or arriving at one
does not press Talk or Confirm. The user confirms the missing Besaid treasure stays
inactive and every eligible seal works. Disabled seals stay listed as currently
inactive. The supplied save's Besaid prerequisite bit is clear, but that file does
not establish current unsaved or later game progress. See the [Baaj seal status and first gameplay checks](features/navigation/baaj_seals_20261020.md).

#### Sin routes and object collection

In Sea of Sorrow, routes account for the returning one-way ledges and speak each
bend. The user confirms these routes work in gameplay.

In City of Dying Dreams after Seymour, the Object list includes four active
moving-platform boarding stops. Request a route, then walk into the listed
boarding region so the game performs the native ride. Request another route
after control returns. The route replan and four boarding stops are offline
verified; gameplay confirmation is pending.

On any **Sin map**, use **F8 > Miscellaneous > Sin object collection > Collect
objects automatically**. It defaults **Off** and saves your choice across maps,
battles and game restarts. Turn it On before entering The Nucleus, for example
in City of Dying Dreams or Tower of the Dead, then close F8. Collection help
works only in The Nucleus and resumes after battles. Confirm the game's reward
dialogues; **Collection status** reads progress toward ten objects. Spikes,
battles, rewards and the next-area transition keep their normal behavior.
Off restores ordinary pickup. The option is hidden outside Sin. Offline
verified; gameplay confirmation is pending.

**Speak auto walk path**, also in Navigation, defaults **Off**. Off announces
only “Auto walking to [destination]” when starting. On reads the route first;
a route with more than three legs reads the first three and then “then N more
turns”. With Auto walk Off, the full route is read.

For a trial pedestal, Backslash gives the push direction and remaining distance,
or says to push once for an animation. Selection and P announce your current
side; the guide and arrival announce the required side. Hold **Space** in the
tested setup to activate pushing; **Confirm** handles spheres. Instructions
announce the actual configured key or controller button. With **Auto walk On**,
select **Pedestal**, press **Backslash**, then **hold the announced push control**.
Release it or use manual movement to cancel assistance. Each scripted animation
stops assistance after that action; request the next push separately.
Sphere placement and removal use the separate
**Pedestal sphere recess** destination. Upper Djose and Zanarkand one-shot
animations remain distinct from held push actions. In Bevelle, read the
current trial step for the boarding direction. With **Auto walk** on, choose
**Read path to current step** to assist the selected ride. At a platform,
hold the stated direction to board. The assist confirms the turns for that
destination. Use manual movement, Confirm or the Auto walk stop command to
take over. With Auto walk off, confirm turns yourself when the junction cue
sounds. For the optional chest, walk into the rail pedestal call point, then
board at the upper platform. Zanarkand floor patterns retain their ordinary
guide actions.

Swimming **Return to ship** and **Dive** prompts announce their native button
bindings; **Examine** announces the configured Confirm control. With standard
Xbox bindings: **Y** returns to ship, **B** dives and **A** examines. Remapped
controls use their actual configured names. **Ctrl+Left** selects the first prompt line, **Ctrl+Up/Down** browse,
and **Ctrl+Right** reads all lines. View/Select then D-pad provides controller
review. Use the announced game button to perform the action.

Paths use concise numbers and directions: `1 south, 2 west, 2 north`.
**Partial steps** in **F8 → Navigation** defaults **Off**, rounding path
distances to whole numbers, with a minimum of **1**. Turn it **On** for
`0.6 south, 1.4 west, 2.3 north`.
The setting changes spoken distances; routes and audio keep their exact geometry.
**Clock directions** in **F8 → Navigation** defaults **Off**. Turn it **On** to hear
the destination's direction as a clock position from the camera, such as `12.4 steps at 2 o'clock, above`:
12 o'clock is ahead, 3 o'clock is right. **Above** or **below** is added when the destination is at
least two steps higher or lower. Route directions keep compass words.

Beacon guidance follows the selected reachable route immediately when enabled.
Wall tones also begin on the current map when enabled, even without a selected
route. They pause outside the focused field; no map reload is needed.

You hear **Movement blocked** once when a wall or ledge stops or deflects
your movement. You can still slide along it. Keep holding the same direction
along a curved wall and the cue stays quiet. Turn, reach a different wall,
or release and press again to hear the next contact. On game versions without
direct collision feedback, the cue depends on how much you slow down.

**G** — read current gil.

**M** — read the current map's native name.

Completed map transitions also announce the destination automatically, for
example **Entering Guadosalam - Shop**, using the game's current subarea name.
The announcement queues behind existing speech.

**U** — toggle the saved unreachable-destination filter. It hides destinations
with no connected collision route or reachable interaction zone. Destinations
with unknown collision data remain listed. Recesses, glyphs, pedestals, chests
and save spheres are never hidden, and neither is the current puzzle guide
step's target: when the check finds no route to one, it
stays listed and its readout ends with **may be unreachable**. When a trial
step changes the room, for example a wall or door opening, earlier results are
dropped and every destination is checked again. This option is also in F8. While a
scene, message or scripted movement such as a pedestal dropping or a lift ride
holds the field, a selected destination that becomes unreachable stays selected
and nothing is announced; the next navigation command reports it. During such a
pause, including a choice prompt that freezes the player, the list keeps its
last reachability results and is checked again once you can move.

### FFX Makalania butterfly hunt

Both the Central and North woods courses have butterfly support. Find
**Butterfly hunt start** in **Objects**, request its route with **Backslash**,
and approach it manually to begin the game's hunt. During a hunt,
active blue and red butterflies appear by name in **Objects**. Select a blue
butterfly with the normal navigation controls and press **Backslash** for a
route. The route checks the current floor and red collision zones, and changes
when butterflies move or change color. Unknown red bounds stop the route.
Follow these routes manually; Auto walk does not steer to butterfly targets.

**Butterfly cues** in **F8 > Navigation audio** defaults **On**. Continuous stereo
guides toward the nearest blue butterfly. A low pulsing tone takes priority when
a red butterfly is close; steer away from that tone. Louder means nearer.
These cues use Beacon volume and remain independent of the ordinary beacon.

- **F1:** distance and bearing to the nearest blue butterfly.
- **F5** or **G:** the game's current time remaining (the game draws no catch count).
- **F6:** toggle butterfly cues.
- **Controller:** normal field destination/category and route commands work;
  **View then X** reads the time, and **L3** toggles butterfly cues.

Catches and actual start/end events are spoken. Collected or disabled targets
disappear; leaving the course cannot be announced as a win. Menus, battles,
lost focus and map changes cancel the cues. 

### FFX Thunder Plains lightning

**Lightning warning** in **F8 > Navigation audio** defaults **On**. A short beep
warns about 0.2 seconds before impact at normal game speed. Press the game's
configured lightning-dodge control once. I on this setting reads your configured
keyboard or controller control. Game speed changes can alter the wall-clock timing.

**Lightning auto dodge** in **F8 > Miscellaneous** defaults **Off**. On supplies
one dodge press during the native window; the game handles its ordinary animation,
counters and rewards. Physical presses still count, including a multiple-press
failure. Menus, lost focus, battles and map changes cancel pending assistance.

### FFX Blitzball

In player and technique menus, **Ctrl+Left** reads the first review line,
**Ctrl+Up/Down** browse previous/next lines, and **Ctrl+Right** reads the whole
buffer. Player selection includes level, HP, speed, endurance, attack, pass,
block, shot and catch. Displayed technique descriptions, costs and effects
keep their native line order. Plain arrows still select in the game.

During **Assign Positions**, **Backslash** announces the position currently
being assigned, from left forward through goalkeeper. The game's prompt is
also read normally. On a controller, press and release **View** before each
review command: D-pad directions match the Ctrl arrows; right trigger reads
the position being assigned.

These keys apply during a rendered match in Auto movement/command mode. They
leave the Sphere Grid and other mod contexts to their existing controls.
Directions and distances use the acting player, or the ball carrier when no
acting player is available. Field players have stable numbered slots; native
roster-name narration is not bound in this pass.

| Key | Information |
| --- | --- |
| F1 | Ball carrier position and acting player |
| F2 | Your five field players and goalkeeper |
| F3 | Opponent positions |
| F4 | Goalkeepers and goal directions |
| F5 | Current score |

Actual score increases announce goals. A change of possession between teams
is announced, including a turnover after the ball was in flight. These keys
are released in Manual A/B. Manual swimming assistance remains outside this
pass. 

### FFX Catcher Chocobo race

In the Calm Lands race, a continuous stereo cue targets the nearest available
balloon ahead automatically while you run. No scan or query key is required;
native movement and pickup events continuously refresh the sound. F1 is an
optional spoken check. Steer toward the louder ear. Equal left/right volume means the
balloon is centered; its volume rises as you approach. The cue uses the native
pickup radius and course direction, including each turn, and stops targeting
a collected balloon immediately. You retain all steering control.

| Key | Action |
| --- | --- |
| F1 | Next balloon's distance, left/right error or centered status |
| F5 | Collected balloons and bird hits |
| F6 | Toggle the saved race pickup cue |
| F8 | Accessibility settings, including Race pickup cue |

Collection and bird-hit counter changes are announced. Finish, menus, foreign
focus and map teardown cancel the cue. F6 resumes its field-beacon function
after the race. Race cues use Beacon volume. This covers the FFX balloon/time bonus race, not FFX-2.

To replace the embedded cues, put `beacon.wav`, `arrival.wav` and/or
`pickup.wav` in a `Sounds` folder beside `dinput8.dll`, then restart the game.
Use mono 16-bit PCM WAV, no longer than two seconds or 256 KiB. Make pickup
audio loop cleanly. Missing or invalid files retain the embedded sounds.

### Sphere Grid

Sphere Grid is announced automatically when you open it and as you move the
cursor:

In Grid View mod mode, press View/Select then **X/Y/A/B** for F2 path planning,
F3 ability planning, F4 forward guidance or F5 backward guidance. **LT** gives
backward cursor guidance and **RT** gives forward cursor guidance. These commands
are consumed only on the Sphere Grid.

* The currently focused character's name is announced when the grid opens
  and when you switch characters with L1 / R1.
* Native node names are announced as you move, including activation for the
  focused character. Unactivated nodes announce the required sphere and quantity,
  including the matching key sphere for a locked node. **I** reads the native description; autodetail can be
  enabled with F7 or in F8. Activation feedback announces the actual character/node.
  Ability nodes resolve the ability's own description, including all text lines.
  Activation feedback includes actual before/after stat values when they change.
  Autodetail skips empty-node descriptions. **I** still reads them.
* In the **Use** list, a greyed-out sphere says “Unavailable” with its name and quantity.
* Movement reads the native confirmation prompt with the Sphere Level cost and
  balance after moving, followed by the selected Yes/No choice. Confirming a move
  announces the character and destination node, plus changed Sphere Levels.
  Native preview start says "Preparing to move" before the delayed confirmation.

**F8 > Miscellaneous > Sphere Grid node numbers** defaults On. Turn it Off to
omit numbers from routine node announcements, movement results and directions.
Directions that call for **F6** always give the number to enter.

**F6** — at a stationary grid cursor in Browse, Move or Use, open **Node number**.
Type the spoken node number and press Enter to select that cursor position;
Escape cancels. Close any grid action menu before using it. Move and Use retain
the game's available-node restrictions and normal confirmations; this changes
the cursor only. Some crowded branches have no direct arrow combination, so
number entry provides another way to select them. Outside the grid F6 retains
its existing context action. 

**F3** — open the spoken ability planner for the character currently active on
the Sphere Grid. Choose an ability with arrows and Enter. The list includes all ability nodes on the
loaded grid, including any node with a native learned-ability ID; stat nodes
are excluded. I reads the selected ability description. Home/End and Page
Up/Down move through the list; Escape closes it. While the planner or F8 mod
menu is open, its keys are consumed so they do not also control the game.
Each ability reports whether its route is accessible with your current Key
Spheres and Sphere Levels. Every locked node consumes one matching key in the
calculation; a route requiring more keys than you own is reported as invalid.

**F2** — on Standard, select a character's path and get a route to its nearest
reachable entry. On Expert, select a stat focus (Strength, Defense, Magic,
Magic Defense, Agility, Luck, Evasion, Accuracy, HP or MP) and route to the
nearest unactivated boost. The latest F2 or F3 selection replaces the active
planner selection for that character.

**Shift + F2** — clear all ability/path/stat selections, close any planner and
restore default guidance.

**F4 / F5** — forward / backward guidance from the character’s position.

**Backslash / Shift + Backslash** — forward / backward guidance from the cursor.

Guidance follows the selected path, ability or Expert stat focus. Without a
planner selection, Standard follows whichever character path the active
character currently occupies; Expert uses its default branches. Directions
use the origin of the requested key, even when the cursor is away from the
character. F2/F3 selection
reports still validate Key Spheres and movement Sphere Levels from the actual
character position. Preview directions leave movement and sphere spending to
the game.

**O** - announce the current character path on Standard, or Expert layout,
the nearest forward/backward branches, and the highlight, actual character
position and neighbouring nodes.
Directions distinguish a required combination ("diagonally up and left") from
single-arrow alternatives ("up or right"). If no single input selects the next
node, guidance describes its relative location instead. Node narration includes
stable node numbers. The grid exit confirmation reads its prompt and focused
Yes/No choice.
F2/F3/F4/F5/O/S and node entry on F6 are active only in the Sphere Grid. Overdrive auto-success is
changed in the F8 mod menu.

**S** — read out how many S.Lv (Sphere Levels) each party character
currently has available to spend. Speaks every party member in turn, for
example *"Tidus 3, Yuna 5, Auron 0, Kimahri 0, Wakka 1, Lulu 2, Rikku 4"*.
Only active while the Sphere Grid is open. Use this to decide who to
switch to with L1 / R1 before planning a move.

Battle speech additions: Mortiphasm targeting now reports its energizing element (the physical-left/magic-right rule is no longer spoken, because the game does not show it); Seymour targeting adds wheel counts. Spare Change/Yojimbo speaks amount and selected decimal step. Formation identifies active party/reserve. Parameter confirmations read prompt/No on entry and Yes/No on focus; I repeats the prompt. Learned Overdrive mode messages include the native character and mode names. No new controls/settings. These changes are implemented and offline verified; fresh gameplay confirmation is pending. [Technical evidence and remaining checks](features/battle/seymour_amount_prompts_20261021.md).

H and target totals use the game's committed HP/MP. Party target maximums use the effective battle maximum, including capacity effects;
Shift+H keeps actual drawn HUD values. HP/MP speech follows what each screen
draws; the former maximum HP/MP settings were removed. [Native source proof and remaining gameplay check](features/battle/hp_sources_20261021.md).
