# Trials, progression puzzles, minigames and airship

The [Sin Nucleus collection helper](sin_collection_20261020.md) is implemented
in source with original-native component/menu checks and guarded deployment.
Gameplay remains unconfirmed. Its default-Off saved toggle is visible on Sin
maps only; actual assistance is qualified to The Nucleus and resumes after entry
or battle. The linked topic records the0.5.9 availability/lifetime follow-up.

## Shared script ownership

`utility_memory.cpp`, `utility_context.cpp`, `utility_scripts.cpp` and prepared
ATEL resources qualify exact chunk/allocation/worker/header/declaration/entry
identities. Native interaction/request/RET events drive features; no background
memory watcher searches for a convenient state. `NativeAction` prepares and
rechecks context, invokes on the verified native owner without a reader lock,
then publishes completion. Workers receive owned guide/text/snapshot data.
Failing a hash/owner/context check refuses intervention and leaves native behavior.

## Cloisters

October22 [destruction-flag follow-up](destruction_flags_20261022.md) verifies
the supplied save is missing Besaid alone, then checks Zanarkand/all six. Auto
now accepts only the original chest's owned final RET and preserves/verifies its
actual Baaj prerequisite before continuing. Gameplay confirmation is pending.

`puzzle_solver.cpp`, `puzzle_completion.cpp`, `utility_trials.cpp` and generated
trial data support Besaid, Kilika, Djose, Macalania, Bevelle and Zanarkand.
The automatic option is separate/default Off; manual `puzzle_guide.cpp`,
`puzzle_guide_owned.cpp`, `puzzle_guide_targets.cpp` and `puzzle_tiles.cpp` provide
step selection, status and path guidance. F9/F10 move guide steps; F11 reads the
current step and Shift+F11 uses the inferred-step route. F8 exposes context
actions and status. Guides are mod-owned assistance, not an extra native menu.
Controller Mod mode then L1/LB now requests the same F11 selected guidance when
that mod control is unassigned. It shares actual-guide/context checks, preserves
saved assignments and does not enable automatic puzzle solving.

### Manual guide sphere transfers

Shift+F11 can revisit verified sphere steps in Besaid and the opening
sequences of Kilika and Djose. The guide uses copied script declarations for
the held sphere, source, destination and native doorway state. A missing
observation or ambiguous layout uses the existing checkpoint and manual
selection behavior. The same native request completion already used by the
guide refreshes those facts. F9 and F10 select a guide step.

- In Besaid, an empty pedestal and the held Besaid Sphere route back to the
  insertion, even if the Destruction Sphere has revealed the chest or the
  chest is collected. The pedestal remains a prerequisite for the final push.
  The Glyph, Besaid and Destruction Sphere pickup steps can also recover when
  the sphere is returned to a recognized source. Permanent reveal flags
  continue to represent the related glyph or chest reveal.
- Kilika uses the entry sphere's identity through pickup, door placement and
  the authored removal. The native door stage ends the opening inference.
- Djose uses the two separate entry recesses because both spheres have the same
  carried value. The native door opening and completion facts prevent the
  scripted clearing of both slots from being classified as an undo.

The retained `puzzle_flow_20261003_1710` reports identify Besaid workers
39–44 and 46, Kilika workers 28–29, and Djose workers 7–10, 44 and 48–51.
The Besaid pedestal transfer uses worker 44 entry 2, including the insertion
and removal at ATEL PCs C19E and C65C. Worker 46 sets the separate, durable
reveal at D4EA. Kilika worker 29 commits its entry doorway stage at 6901.
Djose worker 44 entry 4 sets the opening state at 135FC, requests the two
socket clears at 1362F and 1363A, and commits the open door at 136FE.
The original EV hashes and all 18 referenced worker-zero declarations match
the retained manifest. The `--utilities` x86 fixture replays the state changes
through the production guide in both development and release configurations.

### Checkpoints and later guide steps

The guide uses copied native trial state to track later steps in Kilika, Djose,
Macalania, Bevelle and Zanarkand, including when opened midway through a trial.
It can recover supported undone placements. During native messages, transitions
and held pushes, progress can advance while the spoken selection waits for
control. The Cloister submenu can speak the current step or start its path.

Djose paths use the interactable side of each socket, the reset tile, both gap
approaches and the lift platform. Bevelle and Zanarkand guides point to the
corrected sphere sources and recesses. The guide and navigation list share
neutral target labels, including **Treasure Chest**. The requested guide step
supplies the action and routes by the native worker, even when two targets have
the same label. See [guide design and ownership](../../cloisters.md).

### Automatic trial completion

Natural interaction interception substitutes only the qualified owned script
entry/choice and arranges its actual native solver job. Suppressing every script
is not solving; allowing the original sphere prompt and solver together is also
wrong. Kilika additionally reactivates its exact worker's native active bit before
dispatch. Signal/allocation/epoch/final RET ownership prevents a nested or prior
job from advancing the solver. Disable/cancel/failed transition retires the
owned job rather than leaving an interception armed indefinitely.

Treasure collection and trial/story completion are separate native phases.
Collected native markers skip already collected destruction treasure. Bevelle
uses its rail pedestal as the practical trigger and collects the original
destruction reward plus the remaining verified branch chest before its native
exit. The unverified extra chest count from the report is not invented.
Macalania's separate fayth branch was removed. Native normal first/return exits
and story gates control chamber access; no guessed post-Bevelle threshold or
direct chamber warp is used.

Zanarkand first-visit completion solves the normal gate and preserves the boss
sequence. Return/destruction solving is separate and story-gated. The player
must take the native leave/re-entry path to the next room/encounter; the solver
does not invoke the boss or lift as a completion shortcut. `zanarkand_patterns.cpp`
captures only the interactive display's actual sequence, with a per-display
serial and at most nine glyphs. All27 labels share verified model/colour/graphics
identity between floor, display review and guide; hidden future sequences are
not exposed. The display review is context-owned and supports Autodetail.

Evidence and safe extension: [trial design](../../cloisters.md),
[natural intercept matrices](../../trial_intercepts_20261016.md),
[entry/dispatch ownership](../../trial_entry_followups_20261016.md),
[Kilika initialization repair](../../help_lines_kilika_20261016.md),
[Bevelle treasure/fayth gates](../../bevelle_treasures_fayth_gates_20261016.md),
[Zanarkand labels/sequence](../../zanarkand_patterns_20261015.md).
Retain original EBP hashes, native integer/request/queue/activation replay,
choice-window ownership and entry bodies when extending. An entry name alone
does not establish its arguments or sequencing. User/tester confirmed all six
normal solvers and the Bevelle treasure/Macalania normal-story repairs; a new
report still overrides an older working note.

## Other progression puzzles

`via_purifico.cpp` has a separate default-Off collection action for the original
seven treasure callbacks; native collected bits prevent duplicates. Swim/depth
and exit navigation use the shared Navigation implementation. It is not a new
whole-story solver. [Via collection](../../via_purifico.md) and
[swimming blocker](../../via_swimming_blocker_20261012.md) identify dependencies.

`gagazet.cpp` supports room310's Wakka target and three-swimmer choice through
exact mtgz0700 input/hit operands. The default-Off automatic option preserves
native animations, reveal, completion and route flags. Manual Rikku chooses the
right green opening, Tidus the left blue opening, Wakka the remaining lower red
opening. A wrong partial Rikku choice requires Back/re-entry rather than a silent
rewrite. Native completion bits distinguish the two normal passages from later
story-gated reward/replay bits.

Manual target cues observe the original simultaneous alignment flags0x40/0x80,
with one beep on each native targeting-window entry. October19 removes the
unrequested calibration throw and predicted launch cues. Listen through a couple
of passes and start throwing before the beep, so the ball arrives during alignment.
The retained motions have36+19 animation frames; overlapping script waits and
native animation speed/half-step handling do not by themselves establish a fixed
ring-clock/input-to-hit lead. No manual success, progress or input is changed.
The original30-stage schedules exercise all three speeds with unchanged native
hit predicates. Audio uses the existing separate gate/cancellation and obsolete
queue cutoff. Actual human/device reaction timing remains a gameplay check.

After either trial, return through its local water exit to Mountain Cave; the
next section is reached from the dry cave, not across the same pool. The cave's
Prepare swimming party event and native initializer establish the swimmers and
barriers. Warping an early save alone does not establish that progression.
[Gagazet source/route evidence](../../gagazet_cave_20261016.md),
[October18 historical timing](../../dylan_reports_20261018.md) and the retained
30-stage/MGRP proof explain labels, native counters and current tests. User
confirmed earlier auto solving/returns/cross-water work. New guidance and audible
reaction timing remains a gameplay check; offline hit-window checks are not that
confirmation.

## Minigames

[Optional minigame completion](minigame_completion_20261020.md) records the four
independent default-Off assists: Calm Lands Chocobo training, Remiem race, either
Makalania butterfly course, and Blitzball. November3 repairs setup visibility
across24 retained native Blitz resources and uses the live clock independently
of possession/current worker. All nine native variants, shared utility and
menu/settings/profile checks pass. The warning-free scanned release-flavor
payload is guarded-deployed; prior installers/packages and the remote remain
unchanged by this task. Actual gameplay/audio confirmation is pending.

`jecht.cpp`/`jecht_voice.cpp` own S.S. Winno practice and timed memory prompts.
Default-Off automatic success uses the original practice/memory/result path;
manual cues speak the visible direction plus Confirm, with center requiring
Confirm alone. Captured compound directions and configured bindings matter.
Taunt suppression is scoped to the owned challenge/caption, not general dialogue.
[Jecht evidence and controls](../../jecht_shot_20261014.md).

`lightning.cpp` reads the native Thunder Plains warning-flash producer, offering
an independent default-On warning and default-Off native auto-dodge. Menus,
dialogue, focus loss and battle refuse assistance. The cue uses the native
opening flash. A return to tick zero after the preceding window advanced can
rearm the warning and Auto dodge even if the native bolt count is unchanged.
Both retained Thunder Plains scripts supply the identities and query sequence
for the offline test. The same-count repeat is simulated because the retained
ordinary strike scripts advance the count.
[Lightning evidence](../../thunder_lightning_20261008.md).

`minigames.cpp`/`minigame_memory.cpp` capture original Chocobo training/race state,
statistics and relevant actor movement into a bounded preparation domain.
Context-owned F1–F5 reports and race F6 pickup cue do not acquire global field
key ownership. `butterfly.cpp`, `butterfly_processing.cpp`,
`butterfly_navigation.cpp` and `butterfly_paths.cpp` qualify the active hunt,
original course/actors and collected/current positions. Blue pickup guidance
and red-hazard warning are distinct sounds; F6 changes only that context's cue.
[Butterfly lifecycle](../../butterfly_catching_20261008.md),
[path/course data](../../butterfly_paths_20261008.md) and
[race/audio acceptance](../../gameplay_acceptance_0.5.6.md) retain the detailed
fixtures and untested course limits. Do not turn ordinary NPCs into hunt targets
or retain a previous race/hunt after epoch/reset.

## Airship

October20: [Free Search audio ownership and loop repair](airship_audio_20261020.md)
replaces the failed temporary blanket mute, shares M's actual active search
state across entry routes, and fixes accepted-pickup toggle/generation checks.
Previews are restored. Both actual entry routes still need user confirmation.

`airship_search.cpp` is the existing **free-search** reader and optional approved
six-region picker. hiku2100 W2 Common00A3 captures the world coordinates.
M reads world X, Z, Y under the panel's X, Y, Z labels. Screen X and Y use
absolute values. Screen Z speaks “minus” for a positive world Y. Each
magnitude is truncated to three decimal places, including trailing zeros.
Exact bytecode identity, control/focus and250ms freshness guard it. M reads
coordinates. The separate Hidden destinations setting defaults Off and admits
only the six user-approved regions. Its worker computes steering from copied
camera/cursor facts; native keyboard/controller adapters use configured movement
and a single Confirm, with manual movement/Cancel/setting/context/stall handback.
This does not disclose hidden passwords or automatically unlock arbitrary places.

The main destination list now has a separate accepted native layer reader,
`airship_destinations.cpp`. Native map382, visible cursor26/background10 and
selected row11..25 qualify the actual accepted texture. Exact prepared W9
index/scroll/ID is optional indexing metadata, never a gate on the shown label.
The following Proceed? image selector uses shown layer29 and its accepted native
texture variant0/1 for highlighted Yes/No, with an independent lifetime. Only the
focused image text is emitted. Original UI-language map substitution chooses
the verified transcription; there is no runtime OCR or hidden-list dump.
[Airship implementation, assets, ownership and tests](airship.md) is authoritative.
Both reader profiles pass the original-script/controlled-renderer fixture;
in-game prompt/focus/render timing remains a user-side check. The downloaded
save remains intact. Native Select destination/New location prompts retain their
existing TK producer; free-search controls/assistance remain separate.

## Verification and extension

The October20 [shortcut/password/input record](airship_keys_20261020.md) keeps
Shift+M for the six-region picker; the earlier F3 request was superseded. Guide
F9–F11 ownership now returns unused field keys to the game. Password readback
uses the native subject selector copied with the cells. Implementation and
offline checks are complete for this scope; gameplay and deployment are pending.

Run `run_tests.bat --utilities` for development/release trial and puzzle matrices,
`--jecht`, `--lightning`, `--butterflies`, `--minigames`, `--pedestal`, `--readers`
and `--navigation-audio` as affected. Offline scripts retain exact data/code
hashes and original execution dependencies; animation, physical route traversal,
actual input/render/device timing and story/save combinations are identified
separately. Add a puzzle only after its real first/return/request/RET/collected
states are understood. Do not write guessed completion flags or skip a boss to
make a fixture's expected final room appear.
