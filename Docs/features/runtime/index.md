# Runtime, output, text and input

## Startup without a mouse

FFX and FFX-2 can fail before the title if the game finds no attached mouse.
On a qualifying ANSI DirectInput enumeration made by either game, the proxy
offers one inert system mouse only after a successful, complete scan finds
no mouse. Windows still gets the creation request first. An absent-device
result can use the stand-in only inside that synthetic callback, on the same
factory and thread. Native device results and unrelated errors pass through.

The stand-in reports zero movement and no button presses. It generates no
desktop input and changes no Windows settings. If a build without this fix
crashes before the title on a mouseless Windows system, enabling Mouse Keys
in Windows Accessibility settings is a verified workaround for the desktop
in [issue #69](https://github.com/bladestorm360/FFX-X2-Screen-Reader/issues/69).

The startup fixture exercises the proxy entry point, scans that succeed, stop
or fail, real device forwarding, unrelated creation errors and inert state.
Confirmation on the affected desktop requires starting with Mouse Keys off.

## Startup without a raw keyboard

The FFX and FFX-2 ANSI DirectInput factory qualifies the system keyboard in
the game's device enumeration callback. The Raw Input inventory must
successfully establish a local system without a raw keyboard. Remote Desktop,
failed inventories, unrelated device errors, and direct creations outside the
enumeration callback preserve the system path. If the system offers a
keyboard, the candidate retains that COM device. Its input gets first choice
on each acquisition. An empty native read with an actual window key edge
allows the candidate to use window input for that acquisition.

The same thread owns the foreground cooperative window and the fallback.
Its window subclass observes key and focus events without consuming them.
The existing Windows message handler relays a key before suppressing it for
a mod command so the normal PInput adapter still owns that command. The
fallback carries the event's scan code and extended bit through to DirectInput.
PInput's state read gets a single pulse for a tap between reads. Buffered
reads get ordered press and release records and support Peek. A keyboard
buffer starts disabled and is bounded when the game installs one.

Focus loss retires held keys, pending presses and buffered events even if
the game stops polling. Foreground reacquisition starts clean. The existing
resource gate and epoch also retire pre-load or in-load edges. The fallback
uses the system Common Controls library for its window subclass and uses
no polling thread or desktop-wide hooks.

The x86 startup fixture uses a hidden test window and controlled device
inventory to exercise the real subclass, keyboard-only factory, retained
native device, lost focus, load boundary and ordinary mouse forwarding.
FFX and FFX-2 title and menu checks with the actual software keyboard or
other non-raw input source remain player-side.

## Initialization and ownership

`src/proxy/dinput8_proxy.cpp` forwards the native DirectInput API and starts the
native bootstrap. `reader.cpp::initializeReader` checks speech readiness, the
actual executable name, `configureNativeProfile`, resolved extension signatures
and feature dependencies before enabling hooks. FFX gameplay and the separate
Will-caption profile have different registrations. This is not general FFX-2
gameplay support. `profile*.cpp`, `profile_extensions_data.hpp` and
`Docs/Scripts/Offline/native_extensions.py` keep exact supported identities and
masked original bodies; a similar function name or blanket address delta is
insufficient. Preserve complete body/caller/operand qualification when extending.

With `FFX2_SUPPORT=1`, an exact FFX-2.exe name and SHA-256 select a separate
startup path before FFX extension resolution. The input update, keyboard
updater, window messages and both load boundaries form one required batch.
Map callbacks invalidate speech generations even while disabled. The input
owner reads mode after a map load, when the startup byte distinguishes Last
Mission even if the story value is zero. F8 uses the shared speech settings
and text plans without reading FFX bindings, locale or field state. It opens
from an interactive title, a supported top or system menu, or the controllable
main-story field. The input owner retires the settings menu when that context
ends. Field access requires a completed initial load, enabled field control,
a controlled actor, no control hold, and the ordinary field battle phase.

### Opt-in FFX-2 field navigation

The main-story movement, pad sampling, control withdrawal and Celsius sprite
hooks preflight as a group under the pinned executable profile. Native
callbacks keep ownership of the live actor, worker, floor and input axes.
Navigation requests copy the current targets, pose and any needed collision
data into one of four owned slots. Navigation, moving-target updates, area
names and elevator focus use speech domains 24–27. Preparation decodes names
and computes routes using the same geometry, destination categories and cue
engine as FFX. Auto walk consumes a bounded plan on the native pad sample.
It preserves physical inputs and revalidates the field, target and route
before changing the two movement axes. A confirmed battle can resume a walk
to the same authored destination after control returns.

- Grave scans. Brackets browse. Shift+Bracket changes category. P repeats
  the selected destination and its distance and bearing. U toggles Hide
  unreachable destinations. A field change can interrupt the reachability
  check. The setting state still speaks without a destination count.
- M repeats the current area name, which also speaks on entry. Shift+M
  reads position and field heading. G reads the current gil balance.
- Backslash reads a path or starts Auto walk when enabled in F8, Navigation.
  Press Backslash again or move manually to stop. Route speech gives the
  input for manual jumps and climbs.
- F6 toggles the beacon. F8, Navigation audio includes wall tones, arrival
  sound and previews. Camera cuts, partial steps and clock directions are
  available in F8, Navigation.
- The Celsius elevator reads the focused floor or Cancel. F8, Miscellaneous,
  Menu indexing adds the row position. The native Deck elevator goes
  directly to Bridge.

Movement, pad sampling, control withdrawal and elevator sprite capture attach
as one hook group. A failed attachment withdraws the reader's queued hooks.
Chapter replays check the named bindings against a local archive. Synthetic
fixtures cover copy ownership, guarded hooks, route decisions, native-axis
handoff and speech. Live timing, control transitions, and the three-row
destination order outside Bridge still need a game check.

Active Talk residents use names bound to the script, worker and actor model.
FFX-2 field navigation accepts up to 512 actor records. Its route search
checks triangle bounds before projecting near-target approaches. Kilika
checkpoint dialogue copies actor positions with the opening page and speaks
the nearby guard count before the four-choice prompt.

#### Field navigation gameplay checks

1. Load a Chapter 1 Zanarkand Cloister save in room 153. Approach each lift
   crossing. Auto walk says "Arrived." at the trigger. Expect one "Lift
   crossing ended." when control returns across the room. Rescan for bearings
   from the new floor. A hold without travel stays quiet.
2. Load before the Kilika password checkpoints. In Woods 70 and Pilgrimage
   Road 71, expect "N guards." before the four-choice prompt and the normal
   focused choice after it. The room 71 autosave reaches the 3-guard and
   6-guard checkpoints and the checkpoint with consecutive 3-guard and
   5-guard prompts. Changing choice leaves the count quiet.
3. Load the Calm Lands Central autosave in room 100. Scan for the available
   named residents, including an Argent representative if active. Select a
   nearby resident and press Backslash. Expect directions or Auto walk to
   start promptly. Repeat from a fresh load and with a warm scan.
4. At the Chapter 1 Bikanel camp, browse the camp workers. Verify distinct
   names such as "Camp worker 5" and "Camp worker 7" when those workers have
   active Talk. Check the same name on P.

### Opt-in FFX-2 title and menu speech

The title reader follows the native dispatcher to the verified mode-specific
title overlay. It checks the image layout, code fingerprints and relocated
operands on the native owner. It follows the committed cursor during input,
including the New Game Plus row after loading cleared data. The Last Mission
title uses its own overlay layout. The labels target English in this
development milestone.

The main-story menu reader observes the native field menu update and the
system menu’s focus and visibility events. The native owner copies menu
focus and bounded encoded help into the existing owned speech transport.
The worker decodes the English help text and uses the selected row’s label.
F11 repeats the complete row and help. Latest-focus tickets retire queued
speech and F11 history when a row or context changes. Existing unticketed
FFX and Will repeat behavior uses the shared queue as before.

The main-story Config reader hooks the Config input phase after checking its
prologue. It reads only with the main-story nine-row table active and the
input phase ready. On entry and on a row move it speaks "Label: Value. Help";
on a setting change it speaks "Value. Help". The help is the selected
value's help line, as the game shows it. The native owner copies the encoded
label, value and help from the loaded menu text table, plus the charset; the
worker decodes them. Other story modes and Last Mission stay silent here.

The main-story shop reader hooks the Buy and Sell list inputs, the two
quantity inputs and the shared message constructor after checking all five
prologues; one mismatch installs none of them. A list speaks only while its
parent bar has handed it focus and the list is in its input phase. A row
speaks "Item. Price: N gil. Owned: N", with "Equipped: N" for accessories and
the item help as the description. Buy prices apply the game's price
multiplier; Sell prices are a quarter of the base price, and Sell leaves out
the owned count where the game hides it. The quantity window speaks
"Quantity N. Total: N gil". Only the shop's own call to the message
constructor is read, which carries the capacity and insufficient-gil text.
The Buy/Sell/Done bar and the Sell category bar belong to the shared command
bar reader and are not spoken by this reader.

The main-story Items reader hooks the Items window input and the shared
command bar input after checking both prologues; one mismatch installs
neither. The Items window speaks only in its input phase while the command bar
has handed it focus. A use-list row speaks "Item, N" with the held count; an
accessory row speaks its stock, a field ability row its MP cost ("Libra, 2 MP")
when the game draws one, and a key item its name. A greyed row adds
"unavailable" and has no help line, as in the game; other rows add the item
help as the description. The row speaks again when its count changes in
place, as after Use. An accessory list with no populated rows speaks "No
accessories." once. The command bar reader speaks the focused label and help
of the Items bar, the shop bar and the Sell category bar; a parent bar stays
silent while its child bar or list owns focus. Items, Abilities, Garment Grid
and Shop help use the current keyboard or controller name for supported button
icons.

The Abilities reader hooks the dressphere-slot list and the ability list. A
learn row speaks the ability with "Learning" while it is the one being learned
and "Master" or "current/max AP"; an unused slot says "Empty slot". The learn
confirmation message phase speaks the native message with the ability name.

The Garment Grid reader hooks the grid dressphere list, the Dresspheres menu
and the shared panel update. Dressphere rows speak the name and help through
the character's dressphere remap; the action rows speak their label. The grid
node panel speaks the grid name when it changes, then the node's dressphere or
"Empty", and "Cannot place a dressphere." on a node whose layout forbids one.
The Garment Grid chooser and the Abilities dressphere chooser speak the name
and help. Equip names the slot ("Garment Grid: Vanguard"), its grid,
dressphere and accessory pickers speak like the choosers, and the accessory
picker's last row speaks Remove. Equip and the Abilities chooser add the status
panel beside the list: the eight stats and the shown abilities. The two Yes/No
questions speak the native prompt, with the party members who use the grid,
followed by the focused choice; a cursor move speaks the choice only. The
node editor reads the bound buttons when its placement or switch instructions
first appear and when they change.

For an in-game check, load a main-story save with access to Items and Gunner.
In Items, open Use, move down and back quickly, then cancel and reopen the
list. Expect speech to follow focus and say the reopened row once. Repeat
in Abilities and focus Trigger Happy. Its help and F11 should name the
currently bound button. In Garment Grids, enter Rearrange on a disposable
layout. Expect Place or Switch, Remove and Done with their bindings. Move
between nodes without changing the action, then cancel without saving.
The node changes speak and the instructions stay quiet until they change
or reopen. At the Celsius Cabin shop, highlight a Buy item and press F11.
Expect the item, price, owned count and help.

The party reader hooks the character selector and the Creature status input.
A character speaks with dressphere, level, HP and MP; the level comes from
class EXP and the growth record as the game computes it. The party column
speaks its slot; the roster action speaks its label. Abilities marks creatures
"unavailable" and Creature marks the heroines; a creature speaks its stats and
abilities once the Creature panel shows it. The Creature ability list speaks
"Ability N" or "Auto-ability N", the ability or "Empty", "unavailable" when
not yet learned, and the help.

The dialogue reader hooks the field message window as the game prepares a
page, moves a choice cursor or changes a numeric entry. A new page speaks
once; a leading speaker name gets a colon ("Yuna: ..."). A choice page then
speaks the focused choice, and a cursor move interrupts with the new choice.
Changing or losing choice focus leaves the queued opening prompt available
while its page stays open. A blank choice row says "Empty". Character, item,
auto-ability and location names, value numbers, field time and button labels
drawn through tokens resolve from the loaded tables. Unresolved tokens keep
their pages silent. Button icons speak the bound
key or pad label. Numeric entry speaks the shown digits, then the digit under
the cursor as it moves. The main-story place entries also name the digit
place ("Digit 2 of 4."). A newer value or cursor position retires queued
numeric speech. The latest utterance includes the full value until the
speech backend accepts it. The reader rewords the Zoom legend, the
collected-cipher record and the rating stars. T repeats the open dialogue
page while no cursor is active. A visible mission HUD takes precedence on T.
Last Mission uses the same dialogue owner for tutorials and shop choices.

For gameplay confirmation, move rapidly on Lulu's rest choice in Besaid.
Listen for one opening prompt and the final choice. When the Besaid cipher
entry becomes available, move and edit quickly, then Confirm. Expect the
full value to remain available on opening, only the latest pending digit to
speak, and no pending digits after Confirm. Fixtures cover preparation and
delivery tickets. Actual speech timing requires gameplay.

### Opt-in FFX-2 mission speech

On the Celsius Bridge, talk to Buddy. Mission Select reads the chapter,
completion, location, visible hotspots, difficulty and focused row or action.
Dialogue owns the prompts. Speech confirms departure after the game commits
the destination and entrance. Move quickly across the list, open a mission
popup and cancel back to the list. Listen for current focus and difficulty.
Early saves can have a single destination. Free selection requires the Floating
Ruins mission and Buddy's tutorial. Test travel only on an approved travel run.

In the Floating Ruins, listen for Mission time, the countdown and Mission
complete. T reads the live timer during the race, after entry to the Passage
and at expiry. Urgency tones mark 30, 10 and 5 seconds left. The Jump tone
follows the revealed prompt and its actual action binding. The Mission cues
setting in F8 Miscellaneous controls the tones. Use the existing route for
jumps, switches and ledges. In Chapter 2, Duty Calls reads the chosen direction,
round and satisfaction. T reviews the visible totals. Check that the final
total survives the HUD closing at round 15. Other supported story and optional
HUDs use the same input observer.

Installed-data replays check script and text tokens. Synthetic fixtures
exercise capture and preparation under queue refusal and rapid focus changes.
Audible timing requires gameplay.

### Opt-in FFX-2 Last Mission

The Last Mission flag qualifies the dungeon independently of main-story mode.
All required dungeon hook signatures are checked before the group attaches.
Popup speech and the wall cue each qualify independently. The verified island
uses the field navigator. In the dungeon, M reads position
and facing. Shift+M reads adjacent squares. Grave and brackets browse revealed
markers and frontiers. P reads distance. Backslash describes a route over
discovered floor. Type-7 traps stay excluded until their reveal state is
confirmed. The preparation worker requests a marker name on the next native
update. The native owner rechecks the marker before copying its name. The floor
write and native input update retire pending speech and labels on a floor or
dungeon change. Checking key availability leaves the current visit alone.

Gameplay checks, in order:

1. From a tower save near a repeatable interaction, trigger the same message
   twice. Let the first message clear before repeating the action. Expect one
   announcement per interaction. Leave a message visible and listen for
   duplicate announcements from redraws.
2. Defeat an enemy and listen for damage followed by one defeat announcement.
   The defeat includes EXP when the award is positive. Check HP changes, a
   wall press and an action popup.
3. Browse a revealed destination, then start a name or distance review and
   immediately leave or ride to another floor. Once the new floor takes over,
   expect no speech from the old visit. Rescan on the new floor.
4. Open the tutorial choice, then browse Items, Dresses, Abilities, Status,
   Sort and Config. Move between rows and use F11 for full row help. Open and
   cancel an item action. Check both dress confirmation rows and move quickly
   through a paged list. On a shop floor, check that the focused row names the
   matching item and price. Compare main-story dialogue and garment-grid
   chooser speech on the same build.

Synthetic fixtures exercise dialogue redraws, defeat wording and missing
records, optional hook refusal, shared panel callbacks and visit retirement.
Native event timing and audible delivery still need gameplay confirmation.
Last Mission Save/Load row speech, secret floor labels and a separate floor-clear
announcement remain open.

### Opt-in FFX-2 main-story battle speech

The battle reader checks all 21 hook signatures and the relocated grid and
message queue operands before attaching. If any attachment fails, the whole
reader stays inactive. Rollback withdraws only the group's new listeners. If
MinHook cannot remove an emptied target, bootstrap queues its disable. If both
operations fail, bootstrap refuses the batch. The native owner copies bounded
command, combat, HUD, Scan and reward data. The preparation worker decodes the
English text and feeds the shared speech queue and results review buffer. The
input dispatcher owns the review keys only while the relevant battle context
is active.

- The command queue cues a newly ready ally with “Rikku ready”. Command focus
  names the owner on opening and reads the focused command. Item focus adds
  the available count. Skills can add MP cost. F7 Autodetail controls help
  speech and F11 repeats the complete focus line.
- Target focus names each target and adds displayed HP for allies, for example
  “Rikku: HP 95/300”. An enemy’s resource totals are read from the visible Scan
  panel. Scan also reads displayed affinities, status and immunities.
- Executed actions name the confirmed target, for example “Rikku: Attack on
  Goon”. The reader speaks HP/MP damage and healing, misses, KO, revival and
  known status gains and removals. A committed job change says “Yuna:
  Spherechange to Gunner”. The battle grid reads its heading, current
  dressphere and node, including locked or empty nodes.
- T says “Command: Rikku” or “No active command.” H reads the command owner’s
  HP and MP and O reads the owner’s ATB percentage. Shift+H and Shift+O follow
  the displayed HUD order. Shift+T says “No turn order displayed”.
- The results heading is “EXP, gil, and items earned.” EXP and gil keep their
  opening totals, and earned AP is read by character. With Autodetail on,
  loot joins the automatic results line. On the heading, I reads all awards.
  Use arrows, period or comma to review one row at a time. Leaving results
  retires queued I and arrow reviews. The accepted automatic award summary
  stays queued after fast Confirm. Native level-up banners and visible Next
  or Exit prompts have their own speech.
- A committed defeat on the game-over path says “Game over.” once.

For gameplay confirmation, use English main story and start a battle with
Goons or a random encounter. Check readiness against command focus. Confirm
Attack on an enemy and Potion on an injured ally. Check KO before revival
and compare damage, healing, and status changes with the actions that caused
them. Open the Spherechange grid, move and cancel, then reopen and commit
a changed job. Win, review the opening totals and loot with I and arrows,
and repeat with Autodetail off. On another win, press I and immediately
Confirm out of results. The automatic award summary should still speak.
Explicit review still queued at exit should stay silent. Begin a second
fight and check for stale lines. Use a planned loss to check “Game over.”
before title focus. Scan and MP checks require a fight with those abilities
available. Offline fixtures
cover copied data, ordering and key ownership. Actual hook delivery and
screen-reader timing still need gameplay confirmation.

The normal installer continues to ship the FFX and Will build. The opt-in
X-2 title and main-story menu checks cover synthetic state, identity refusal,
settings input and the production speech queue. Build-matched gameplay on the
landed revision remains part of X-2 qualification.

The native owner captures ready scalars/encoded data. `hooks.cpp`, `hook_calls.cpp`
and `native_action.hpp` preserve original argument stacks, registers, return and
callee cleanup; handlers do not reconstruct arbitrary guessed native prototypes.
`NativeReaderAccess` is a nonblocking admission gate. `resource_reset.cpp` publishes
generation invalidation at map/resource teardown, and `resetOwnedReaders` retires
feature state. `owned_retirement.cpp` handles owned-object destruction away from
native callbacks. `atel_resources.cpp` copies bounded physical resources and
prepares immutable identities/declarations for later native lookups; it avoids
rehashing whole scripts in an interaction callback. `native_worker_index.hpp`
qualifies loaded worker/header/chunk identities and caps collection at500 loaded
workers/1024 locals. A pointer retained only as an identity token is not worker
permission to dereference it.

Hook registration may skip a failed feature target. Shared loader, menu,
input-owner and script-lifetime targets remain required. A partially applied
batch disables dispatch before rollback and keeps its trampoline storage
resident. An untracked resource call pauses reading until its own thread
proves the frame unwound or exits. A reset blocked by retirement retries after
the worker publishes reclaimed capacity. A reset exception can retry at the
next native PInput boundary. The first dropped field arrival is logged.

See [current ATEL ownership](../../atel_field_owner_20261013.md),
[thread/reset repairs](../../threading_freezes_20261009.md) and
[SDL ownership](../../sdl_owner_20261012.md). Earlier polling/synchronous designs
in the historical architecture are superseded by current capture/owned domains.
The read-only prototype bridge exposes a small verified address whitelist; no
Frida process, Gadget producer or prototype JS ships in this path.

## Output and text

Feature producers build `TextPlan` recipes (`text_plan.hpp/cpp`,
`ready_game_text.cpp`, `utility_text_plans.cpp`). Native work copies bounded ready
operands and records formatting operations; preparation decodes text, joins rows,
formats values and creates owned buffers. A plan has128 nodes and114688 payload
bytes. Invalid/oversized data is rejected, not silently converted into an unsafe
unbounded read. Receiver/domain IDs own the downstream feature state; do not add
a second producer to compensate for a missing original event.

`speech_capture.cpp` provides the1024-event/512Ki-character bounded capture
transport. `speech_queue.cpp` and `speech_domains.cpp` preserve sequence,
generation, modal, tutorial and cancellation anchors. Maintenance retires state
even when canceled packets never reach their ordinary consumer. Equal text from
distinct native/user events remains distinct. Existing page/cast/phase guards
use native identity; text-content deduplication is not an allowed substitute.

`speech.cpp` and `prism_backend.cpp` serialize backend ownership, including
speech+braille and intentional braille-only output. Backend selection comes from
the current backend snapshot through F8. Voiced-dialogue policy belongs to the
dialogue producer, not a blanket speech filter. `log_capture.cpp`,
`log_history.cpp` and `speech_capture` retain producer-tagged evidence for
diagnosis. The Speech setting does not remove keyboard/menu control. See
[PRISM ownership, migration, dependencies and tests](../../prism_migration_20261012.md).

When adding output, capture on the real originating thread, carry owned data and
context into a plan/domain, and reject obsolete output at emission. Test cold,
busy, large and rapid actions plus reset/queue pressure. Asynchronous placement
alone does not prove a short audible response. Existing component measurements
and simulated SDK boundaries are labelled in their receipts; hardware/game/voice
timing requires user-side confirmation.

## Native text and localization

The Escape menu can open before DirectInput reports the opening Escape press.
The native visibility setter confirms the opening and qualifies that physical
press once. A key release or native close retires that qualification. A new
Escape press closes the menu with normal speech interruption. When the same
menu and movie reopen on Resume, the existing localized row and help can be
queued without waiting for another focus event. The normal focus callback
remains available if the opening speech queue refuses that request.

The shared memory reader checks every region spanned by a bounded copy before
accessing bytes. Guarded and uncommitted pages fail with the destination
untouched. Checks use Windows page metadata and leave protections alone.
Native ownership still qualifies lifetimes because a region can change after
inspection. The original exception handler remains the final copy guard.

`game_text.cpp`, `text.cpp`, `message_text.cpp`, `owned_text_decoder.hpp` and the
ready-text adapters decode the actual native getters/order. `button_glyphs.cpp`,
`game_binding_input.cpp` and copied controls translate native logical action
tokens through configured keyboard/controller bindings. Do not replace a native
button with a guessed fixed key or expose invisible records as screen content.
The explicit pathfinding name exception is documented in Navigation.

`Polish text` is persisted as Auto/forced Polish for a verified unofficial font
and area-name translation. It is not official language support or a Polish mod
UI. Native game text follows the game's getters; mod-owned settings/guidance
remain largely English. A complete mod UI translation catalog and persistent
manual mod-language override are not implemented here. Native resource-specific
image labels must be verified for their locale; an English transcription cannot
be presented as verified in every language. See
[glyph evidence](../../swimming_controls_20261009.md) and the locale cases in
`polish_text_followups.inc`/`help_native_replay.inc`.

## Input and settings

### Whole-mod toggle — November16

Ctrl+Shift+F12 toggles the process-lifetime, default-On `modEnabled` atomic in
`mod_state.hpp`. It is separate from the saved Speech preference. The shared
proxy starts `mod_toggle.cpp`'s foreground-qualified keyboard listener for FFX,
FFX-2 and Will; unsupported fixture executables never install a desktop hook.
The listener keeps press/repeat/release ownership and only requests work from
the verified FFX PInput owner. FFX-2 retains its existing unsupported-reader
status but can speak the two toggle confirmations.

`hooks.cpp` skips ordinary enter/return readers when Off; installed
trampolines stay in place. Four allocation-lifetime observers continue bounded
capture/invalidation: EV loader, allocator, free and ATEL worker construction.
Native resource scopes also remain tracked without running their reader
callbacks, so enabling waits for a safe owner boundary without blocking it.
DirectInput COM adapters and XInput imports also
forward the original result. Pending native actions and input commands lose
their generation. The PInput transition cancels Auto walk including battle
resume, pedestal/puzzle/minigame assistance, console context, captured keys,
controller mode and audio previews. Controller edges collected before the
transition are discarded; held controls drain before accepting fresh commands.
The first DirectInput snapshot seeds physical holds without firing old shortcuts;
the first buffered batch remains game-owned, including Peek/consume pairing.
The SDL mixer submits silence while Off.
The existing speech worker owns stop and exact toggle feedback through a
reserved control slot independent of full ordinary queues. A durable toggle
serial clears repeat history even when generation markers are dropped.

November16 follow-up: the user's 18:29 log shows generations 11/12 on the
"Load this file?" dialog. The reserved toggle path bypassed the ordinary text
log and discarded the requested interrupt flag. Thus the missing text record
does not prove a generation or Off-gate rejection; the original backend result
was not recorded. The worker now submits both confirmations with interruption
and logs their text, toggle serial, acceptance and backend-call duration.
The old one-utterance resume protection let a second automatic focus line cut
off On. Protection now lasts until the next input-silence request, and text logs
report the actual interrupt flag sent to PRISM.

Resume previously treated `scene == 0` as a field, although title/save-load
room 23 also has no field-window ID. Automatic map reading now requires
`activeField()`. Native navigation collection excludes room 23, while genuine
field-data failures still report explicit requests. These errors were fresh
generation-12 output, not evidence of a replayed old speech queue. Native
Yes/No callbacks re-read current focus after reset, including focus changed
while Off; no cached answer is replayed. Claude's removal of the injected-key
filter is preserved.

On re-enable, the owner retries a temporarily unavailable reset, then captures
the current game context, visible dialogue, battle or Grid state. Initial menu
observations use `Event.arrival` to read an unchanged native focus. No missed
event queue is replayed. Allocation receipts and prepared immutable ATEL data
now retain their actual allocation lifetime across Off/On. Speech generations
still cancel old commands, speech and navigation snapshots; they no longer
retire live resources. Frees and replacements observed while Off invalidate
exact receipts, including address reuse. Worker cleanup preserves live banks
while Off, and newly loaded files are captured/prepared while Off. A full
receipt registry refuses a new capture until an actual free makes room; a
toggle cannot evict a still-live receipt. No pointer scan or current-memory
rehydration fallback was added. Field facts, geometry, names, destinations and
puzzle state are freshly captured after enabling in the current area.

Offline coverage includes installed mixed-ABI hook passthrough, native keyboard
and XInput handback, speech queue pressure/history, unchanged menu arrival,
mixed audio silence, retained live ATEL receipts, Off-state frees/address reuse,
full receipt pressure, same-area navigation/guide recovery, an area loaded while
Off. See
`src/native/tests/run_tests.bat` and its `--atel-resources` target. Real gameplay,
audible output and physical input timing remain unverified for the repair.
Only the user's explicitly supplied session log was read. No deployment,
game launch/control, Tester Logs access or commit occurred.

Prioritized nonvisual gameplay procedure after an independently authorized
deployment:

1. In a field, toggle Off/On without changing area. Press `]`: expect a current
   destination. Then load or change area while Off and enable there:
   destinations must belong to the new area. No old walk, puzzle action or
   readiness announcement may resume.
2. On "Load this file?", toggle Off. Expect "Screen reader mod off" as the
   final utterance. Change Yes/No while Off, then toggle On. Expect "Screen
   reader mod on", followed by the current answer without cutting off On.
   Leave the dialog idle for at least five seconds: no old answer, map-name
   error or navigation-unavailable announcement should follow. Repeat without
   changing focus. The log must record both toggle texts and accepted backend
   submissions; log acceptance alone does not prove audible NVDA delivery.
3. In a field, start Auto walk or pedestal assistance and a cue/preview. Hold a
   captured key, toggle Off and release it. Expect only "Screen reader mod off",
   stopped movement/cues and normal game keys. Footsteps must stop when native
   movement is released. Repeated held toggle presses must not toggle again.
4. In an unchanged menu, toggle Off/On. Expect "Screen reader mod on" followed
   by the current focus. Repeat on a shop row/quantity, Save/Load, confirmation,
   naming and Grid screen; I/U must describe the current selection. While Off,
   change native focus and confirm no old selection is read on return.
5. In battle, toggle Off across a native turn, then On. Expect current battle
   state without old damage/dialogue or a suspended Auto walk resuming. Repeat
   with rapid Off/On pairs and focus changes; no key or controller latch.
6. In FFX-2, verify both toggle confirmations and native key passthrough only;
   this does not add FFX-2 reading. Verify plain F12 still reaches NVDA.

Luna made the player documentation and three mechanical shop/naming arrival
edits; the implementation owner reviewed those changes. A separate code review
identified the dialogue, snapshot, pressure, reset-retry and receipt repairs.
Build/test evidence and final counts are recorded in `CODEX_MEMORY.md`.

### Native input and saved settings

`input.cpp` routes context-owned commands through a64-command FIFO, draining at
qualified native PInput/Help/field returns. Focus, generation, revision and
feature context retire obsolete requests. Keyboard bindings remain independent
of controller mod mode. `direct_input.cpp` preserves exact COM ABI, device
ownership, Peek/buffered semantics and Release lifetime. Foreign devices/threads
are not used as permission to mutate shared decoder state.

Windows message callbacks use the native hook parent's identity to recognize
ANSI and Unicode forwarding. A return dropped during loading or generation
retirement leaves no nesting state behind. DirectInput corrects the type-7
Japanese-106 scan codes before translating with the active Windows layout, for
both keyboard state reads and buffered input.

A key's original press determines where its release goes. A menu can neutralize
a held game key in state reads through release while still delivering its
buffered or Windows release. Controller fallback keeps consumed controls neutral
until release and neutralizes newly held controls while a mod modal is active,
including the native DirectInput decoder when its SDL frame is stale.

The October20 local developer console reserves Shift+F1 through queue pressure
and focus/console handoff, preserving plain F1. Existing chords default to
ordinary handback. [Design, bounds and regression evidence](console_f1_20261020.md).

Contextual help uses the same shifted-chord registration and native-return
dispatch. It checks the current layout's question-mark mapping and both
configured keyboard slots for every native keyboard action. Missing binding
data, text entry or resource loading leaves the key with the game. A claimed
press stays consumed if the command queue is full. F8 Help works independently
of keyboard layout and bindings.

Plain **L** uses the same read-only native binding snapshot as Shift+Slash.
The input queue retains the claim through release and rechecks availability
at the native return. DirectInput and Windows messages supply modifier state.
A mod modal still owns its input, and an accepted L invokes the global repeat
queue without activating a row. This reuses the F11 repeat history, which
stores game or navigation announcements and skips mod-owned Help and settings.

`physical_gamepad.cpp` exclusively owns SDL initialization/device enumeration,
event pumping and snapshots. `controller.cpp` consumes copied states at native
input boundaries, preserving ordinary input and consuming only reserved commands.
Snapshots include discrete edges and current analog values; stale/failed owner
publication returns control to native input. The private2ms owner cadence and
10ms freshness guard are component design values, not a measured DualSense
end-to-end guarantee. [Controller and focus evidence](../../tester_report_20261015.md)
and [DirectInput contract](../../direct_input_ownership_20261012.md) describe the
native decoder routes and the original latency failure.

View/Select arms controller-only mod mode; face commands and binding capture
retain context ownership. Battle reserves right-stick read commands; Grid faces
mirror F2–F5 and triggers mirror cursor route keys. October18 Grid commands now
join the keyboard FIFO at native return, preventing an earlier snapshot phase.
Do not move ordinary pass-through movement into that queue.

November4: Mod mode then L1/LB reads selected puzzle guidance through the same
unshifted F11 handler. `mod_menu.cpp::puzzleGuidanceAvailable` exports the existing
actual-guide predicate to the native owner. `controller.cpp::puzzleCommandContext`
additionally rejects battle, Grid and native menus, and is rechecked by the
ordinary queued-input return phase. The fixed fallback yields to an eligible
saved LB mod binding; command IDs, binding defaults and INI schema are unchanged.
F8 still owns LB as Home, and ordinary native shoulders retain their controls.
One edge queues one command; complete/drain consumes both native decoder routes
even on queue refusal. No guide producer, physical hook, worker wait or map work
is added. Existing guide text/localization and selected-step semantics are reused.
Focused real-SDL bridge, SDL-owner, mod-menu and input fixtures cover this route;
the single scope/status/evidence record is the
[November4 ledger](../../plan.md#november4-controller-puzzle-guidance--scope-ledger).

`settings.cpp::options` is the authority for defaults/ranges/INI keys. F8's
`mod_menu.cpp` groups Speech options/Audio/Navigation/Miscellaneous, bindings, backend, active
trial, Gagazet and optional airship choices. Defaults include Autodetail Off,
menu indexing Off, Auto walk Off, hidden destinations Off and automatic
assistance Off. Manual puzzle/timing cues have independent On defaults.
Settings use atomic values and deferred persistence to `FFXAccessibility.ini`.
Reapplying a current value leaves the file unchanged. On the settings worker,
an Accessibility save takes a shared game/launcher mutex, copies the current
INI beside the original, applies changed keys, flushes the copy and replaces the
live file. The first save still writes the full defaults and selected values.
The existing INI encoding, sections and setting keys are retained. Failed
publication keeps the changes pending and cleans up the temporary copy.
Controller bindings retain their existing writer and share its serialization.
Keep file I/O off native callbacks. Extend the enum, options, menu,
capture/value presentation, docs and fixtures together. Details and controls are
context-owned: N reads entered text on the naming/password keyboard and native
help elsewhere. Speech options contains default-Off Speak punctuation names.
I reads current detail, Shift+I reads displayed controls, F7
changes Autodetail, F8 enters settings. [Player controls](../../controls.md) gives
the complete bindings and context exceptions.

Run `run_tests.bat --input`, `--controller`, `--sdl-owner`, `--speech`, `--abi`,
`--threading`, `--tail`, `--native-actions`, `--accessibility` as relevant.
`input_dialog_focus_fixture` separately covers root/child UI exclusion and
foreign-process focus. Changing producer ownership requires downstream output,
retirement and source-to-usable tests, not only a helper benchmark.

October20: F9/F10 now require a supported guide, and F11 requires naming, guide,
native menu, battle or Escape. Ordinary field F1–F5/F9–F12 pass through; F6–F8
remain reserved. [Ownership, native evidence and verification](../puzzles/airship_keys_20261020.md)
also documents the retained Shift+M search chord and Password subject. These
changes passed checks and guarded deployment with the Baaj repair; installer/package
remains held. [Current delivery](../navigation/baaj_seals_20261020.md#delivery-bounds-and-review).
