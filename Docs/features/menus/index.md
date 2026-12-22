# Menus, dialogue, Help and Sphere Grid

## Contextual mod help

**Shift+Slash** reads the frontmost screen's shortcuts, and **F8 > Help** reads
the mod menu controls followed by the game screen's list. Escape takes priority
over the underlying Grid or battle. The Sphere Grid planner and Wakka's reel
picker speak through their existing modal owners. The planner uses the UI
language captured with its grid snapshot. Other help uses the current game UI
language. Shop, line review, displayed controls and Sensor tips use the same
availability checks as their commands. Cloister, Via Purifico and Gagazet
guides have separate instructions.

## FFX mod menu context

Open **F8** on the title screen, during controllable field play or from a
supported native game menu. The opening and attract sequences, movie
playback and loading release the mod menu and pass the shortcut through.
If the attract demo starts while settings are open, the overlay closes
and the game runs the demo normally.

The input owner uses the native room and menu state. The movie reader
publishes the current playback episode from its existing update callback.
The gate applies even when the clip is muted or paused. Leaving a valid
context releases capture silently at the native input boundary. The
title countdown stays under game control.

## Field item focus and system popups

Items, Key Items and Abilities keep the native two-column focus order. A
zero-quantity or trailing blank cell in a valid row says “Empty” and retires
the previous description from both **I** and Autodetail. Existing Key Items
ownership checks and native Customize and Overdrive visibility stay in place.
An invalid row produces no announcement. With Menu indexing on, the worker
uses the copied cell index and item total for these grids, and the native row
index and total for equipment, Customize and Overdrive. The three grids omit
the position outside their item total. New field labels and positions follow
the eight supported game UI languages.

The Items controller's phase-zero callback can repeat for the same opening.
The existing scene open/close hooks retire the initial-focus record when the
Items or Abilities scene membership changes, including beneath an overlay.
The Items controller also retires it on accepted item use or grid cancel. The
record holds one focus key, a resource generation and an opaque window offset.
The reader records the initial focus after a successful queue submission.
Another opening, window, resource generation or ordinary focus change can
speak the same words. The record stays on the native owner. The worker
formats copied text, counts and language. No new hook is registered.

Both system popup callbacks reset the remembered slot and answer so the same
selection reads when the popup opens again. If Confirm replaces a question
with a loading or status popup inside the native action handler, the question
revision retires the returning cursor. Existing prompt and Autodetail ordering
remain attached to the current popup. The public `--menu-speech` fixture uses
production scene, menu and speech code with synthetic windows and exercises
reopening, cancellation, detail retirement, localization and indexing.
[PR #4 review and verification](../../plan.md#november24-pull-request-review-hold).

### Field availability and menu rejection cues

Field Items and Abilities announce that a populated row is unavailable when
its native usability byte is zero. The field reader captures the byte with
the current focus and preserves quantity, position and description behavior.
The original field confirmation callbacks at VA `008c6a00` and `008c6a10`
read that same byte. The field rejection cue listens for the buzzer from
the active Items or Abilities grid handler (`008c6da0`).

**F8 > Miscellaneous > Unavailable cue** is a separate saved option that
defaults Off. It also listens for rejections from the native manual battle
menus. The battle cue requires a confirmed sound call into the expected
profile target and checks the native menu caller. The reference command
handler at VA `0089c870` and the contributor's installed-profile call site
identify this edge. Tidus's Overdrive at `00892290` and field scripts use
the shared sound routines for their own feedback.
The cue leaves those uses to the existing game and mod audio.
The row labels, spoken cue and F8 option text follow the eight native UI
languages.

The battle row reader observes the already-computed result at the two
command draw calls. In the retained reference image the returns are at RVAs
`49FF0D` and `4A66AD`. At each edge the window is in EBX and the row
is in ECX. The game skips `-4` and greys out other negative results. The
reader matches the active cursor, window, actor, command record and generation
before using the result. Its check waits for the corresponding native draw.
Weapon, Armour, Change, numeric pay prompts and Summon character IDs retain
their established readers. The normal availability function runs once on
the game's own path, including calls that rebuild its lists. The mod uses a
copy of the returned value. The startup guards require the matching draw
instructions for each profile before using that route.

October21: [Formation membership and parameter confirmation speech](../battle/seymour_amount_prompts_20261021.md)
use the actual front-party roster and copied native prompt/Yes/No values.
Original descriptions and Autodetail ownership remain intact.

The October20 [password subject/input follow-up](../puzzles/airship_keys_20261020.md)
is implemented, offline verified and guarded-deployed with Baaj; gameplay is pending.
N/F11 says Password in the qualified airship password keyboard; ordinary naming
keeps Name. The broader feature statuses are in the [register](../status.md).
Autodetail is persisted and defaults Off; F7 toggles it and I reads the current
description. The complete settings/default and key tables remain authoritative
in [settings](../runtime/settings.md) and [controls](../../controls.md). Native
game-language text comes from game getters; locally authored UI labels remain
English, with no full mod-interface localization catalog yet.

## Native menu/detail flow

`field_menus.cpp::installFieldMenus` registers native field menu events and the
I/N detail/help routes. `field_details.cpp`, `field_targets.cpp`,
`aeon_attributes.cpp` and `game_details.cpp` obtain current native equipment,
items, abilities, quantities and character/Aeon information. Native text getters
and current selected handles are authoritative; labels must not be inferred
from a remembered row number. `selection_details.cpp` captures a context/detail
token so late description assembly cannot replace the newly focused screen.
`TextPlan` carries the ready data to worker formatting and the shared speech
adapter. Autodetail and a manual I request use the same selected context.
The field hook compares pre/post selection keys and captures a prepared text plan
at the native return point; record names/descriptions are resolved through the
screen's native getter family. Manual I dispatches in context priority order
(Escape/results, summon detail, status review, then ordinary selected detail),
so the focused screen retains a single producer. Context tokens and reset paths
retire delayed work when focus or screen identity changes. See the source locators
in the [coverage audit](../documentation_audit_20261020.md).

`system_menu_capture.cpp` and `system_menus.cpp` qualify actual system menu
selection/population events. `status_review.cpp`/`status_grid.cpp` assemble owned
review rows on preparation; native callbacks provide rows, identity, roles and
ordering facts. Reset/close invalidates the context even if a queued packet was
discarded. Keep descriptions, manual review, buffer arrows and Autodetail tied
to their screen rather than installing a global competing reader.

Detailed evidence: [field targeting and Customize](../../field_target_customization_20261008.md),
[menu follow-ups](../../menu_followups_20261014.md),
[inn/item/battle corrections](../../inn_menu_battle_followup_20261008.md),
[native row/buffer and sold-item follow-up](../../help_lines_kilika_20261016.md).
The older documents retain their exact native offsets/tests; later corrections
in the linked follow-ups take precedence.

## System screens

[Equipment capacity management](equipment_overflow_20261103.md) reads the native
keep/discard lists, replacement focus, selected equipment and capacity warnings.
I/Autodetail use current modifiers; all selection/discard decisions remain native.

[November2 shop detail separation](shop_details_20261102.md) keeps selected
modifiers then the displayed compared character on Autodetail/I. Qualified U
reviews the visible comparison pane independently. The default-Off Automatically
read extra info option is immediately below Autodetail; manual I/U remain usable
in every automatic-setting combination. No computed stat comparisons are added.

`save_load_menu.cpp` and system slot capture distinguish populated, empty and
unavailable slots, native focus and native help text. `shops.cpp` handles native
shop/sell/customization lists and prices; `confirmations.cpp` owns confirmation
prompt/choice changes. Customize's live equipment table is rebuilt after sales:
the selected handle and original visibility predicate reject sold/hidden
tombstones even when the numeric row has not changed. A stale menu index is not
an equipment identity. `naming.cpp` supports the game's actual naming keyboard
and selected text. [Password/name controls](../puzzles/airship_password_20261019.md#passwordname-keyboard)
explain contextual N/F11 readback, copied four-byte cells, the default-Off
punctuation-name setting, ownership and verification. These readers do not edit
saves or invent undisplayed items.

`monster_arena.cpp` is a separate conditional-menu reader for scene11, native
menu kinds8/11 and room307. Initializers arm an opening announcement; the input
return arms changed focus. The outer draw at RVA36F960 qualifies text and digit
submissions by their native SPS2 entry. The selected row, numeric capture count
and displayed page controls are copied into `CopiedTextPacket`. A row still
speaks when the renderer supplies its name alone. Page controls speak once on entering a
capture page and are available again on I. A separately drawn title is tied to
the open Arena window, while row and footer text are tied to the current page.
Closing the Arena retires both. The frame and draw depth are thread-local. The
copied-text worker decodes the ready bytes and controls speech order. The reader
fixture covers the native focus and render cases, and the copied-text fixture
covers a page change before the queued title reaches the worker.

Native menu rows/settings and owned review pages are different contexts. Most
screen readers do not have independent enable switches: Speech gates event
speech globally, while Autodetail independently controls descriptions. F8
settings and manual read commands stay available when speech is disabled. New
screens require their real native focus/population event, label/detail getters,
row identity and close/reset path. Test initial focus, rapid changes, empty/locked
rows, equal labels, no-Autodetail/manual I and leaving during preparation.
`run_tests.bat --readers` covers both reference and installed profiles; related
real getter/predicate replays are included in that host. Its offline coverage
does not establish every localized image page or physical reader output.

## Dialogue and review

`messages.cpp::installMessages` observes native TK windows/pages and subtitles,
preserving prompt, option and current focus as separate facts. `message_text.cpp`
decodes copied native tokens; `copied_controls.cpp` retains only displayed footer
actions. T repeats the current dialogue when its context is active. Repeated
native events with the same wording still have separate output. Native tutorial
protection and cancellation anchors prevent reader input from erasing a pending
page; those are lifecycle guards, not content deduplication.

`dialogue_voice.cpp` ties suppression to actual native voice playback, including
failed/muted/unvoiced paths. The Voiced dialogue setting offers suppression,
braille only, or speech anyway; silent braille mode does not substitute speech
when there is no braille display. `movie_dialogue.cpp` reads native captions and
audio ownership, including the separately supported Will executable.
`blitz_review.cpp` exposes contextual Blitzball information/review without a
second dialogue producer or automatic Blitzball solver. Jecht's special prompt
classification is scoped to its qualified minigame; it does not globally mute
dialogue. See [voice/PRISM](../../prism_migration_20261012.md),
[Blitzball and navigation](../../navigation_blitz_autowalk_20261007.md) and
[Jecht ownership](../../jecht_shot_20261014.md).

Run `--dialogue`, `--movie`, `--readers` and the affected speech-domain fixture.
Native voice/render/device dependencies simulated by those hosts remain
distinct from user-side playback confirmation.

## Help pages

These are the out-of-battle Tab-menu Help category, including pages titled
**Battle Mode**. `help.cpp::isHelp` qualifies the Help scene; it is not a battle
state reader. `drawing/decoded/rendered/drawn` observe native page identity,
accepted text/image draws, coordinates and selected entry. Native menu prompts,
characters, content and controls have separate `HelpRowRole` values. Preparation
sorts/splits the native line structure into owned buffer rows.

Entry announces the native prompt before the focused item. Unknown character
slots retain the displayed unknown value; the prompt is never row0. Ordinary
information pages support arrow review and Autodetail; I retains full-page
reading. The displayed footer is omitted from body rows and read through
Shift+I; a context with no footer says No controls displayed. Native directional
links take priority on menus. Reference menu left/right do not accidentally
become buffer reads; Basic Terms keeps its ordinary native arrow navigation.
Only verified locale-specific diagram words are reconstructed from images.

Page/context/serial guards admit legitimate same-page moves while rejecting a
late assembly after closing or changing pages. Keep captures at the original
Help update/draw phase: input PInput/field returns alone miss Help I/F7/review
commands. [Help identity, prompts and native links](../../help_navigation_quit_20261015.md),
[native lines/controls](../../help_lines_kilika_20261016.md),
[opening/escape corrections](../../opening_escape_help_20261014.md) and
`help_capture_followups.inc`, `help_native_replay.inc`,
`status_buffer_worker_fixture.cpp` provide
the retained original/worker cases. User confirmed buffer assembly; individual
new locales/image diagrams need their own evidence and confirmation.

## Escape and title

`esc_capture.cpp`, `esc_settings.cpp`, `esc_details.cpp` and system confirmation
handlers capture native focus, captions, values and control rows. Special
Features displays F1–F4 instructions; arrows/Enter are not substitutes for those
native toggle keys. Feature changes on the field announce feature and resulting
state. Quit prompt and highlighted Yes/No are separate events. `intro_cue.cpp`
owns the generic title instruction Press B or Menu/Start; it does not try to
guess first-launch input hardware.

While F8 is open at the title, `test20` worker 4 entry 2 still runs.
Its private integer at declaration 4 (0x56000000, one element) increments
at script offset 0x0e04. Button input and a changed title row reset it at
0x0e0d and 0x0e20. After 1,200 idle updates the script fades and requests
room 348 at 0x0e64. The menu observes positive writes through the existing
ATEL setter hook and defers a zero through the same setter to native return.
This requires room 23, the verified script checksum, the same live worker,
entry, allocation and declaration, and continued menu ownership. Closing F8
leaves the native idle interval intact. A demo already fading can finish.
Opening F8 on the update that reaches 1,200 may not stop that demo: the
order of the 0x0e04 increment and the 0x0e64 compare within one update is
not verified.

[Title/settings](../../title_prompt_and_settings_20261014.md),
[opening and Escape](../../opening_escape_help_20261014.md),
[quit correction](../../help_navigation_quit_20261015.md) and
[current release note](../../release.md) explain native owners and checks.
New value readers must capture the actual accepted value/change, not merely the
key press. Preserve native input and independent F8 accessibility settings.

## Sphere Grid

`sphere_grid.cpp` owns native open/close/selection/character/activation/movement
events and contextual keys. `sphere_data.cpp` captures the selected native node,
layout links, positions, stock and text. `sphere_owned.cpp` transfers bounded
snapshots through tickets to its preparation domain; no borrowed getter/pointer
is used to compute routes on a worker. The snapshot carries the UI language ID
captured on the native thread for localized node number suffixes. A maximum1024-node/1023-link fixture checks
the transport, plus source reuse/getter denial, reset recovery and no native
heap work. These component timings do not establish real audible/hardware latency.

The Sphere Grid reader uses the movement callback's identity to distinguish
Move and Quit, which share the choice window. On Move prompt entry, it reads
the preview cost from the grid engine at `+0x1161C` and the selected character's
saved levels at `+0x3B`. The native confirmation spends that cost and the native
level display draws that same post-move balance. Valid values are appended to the
prompt before the queued Yes/No choice. The Use list reads its native row
availability byte and says the label with the name and quantity. Node type 1
skips automatic description speech and keeps the native description on **I**.
Added speech uses the current game UI language. These observations use existing
native events and leave movement and inventory actions to the game.

`sphere_paths.cpp`, `sphere_sections.cpp`, `sphere_expert.cpp`,
`sphere_orientation.cpp` and `sphere_planner.cpp` own route/cost/branch behavior.
Standard character sections are qualified against the preserved full layout;
Expert uses its separate layout/stat focus. Ability planning belongs to the active
character and preserves independent destinations. Movement costs retain native
quarter-level travel history, locks split rounded movement commits, and key
requirements are cumulative. Directions use the recovered native selection
rules, distinguishing a required diagonal from alternative single-arrow choices.
Do not replace these with a simple angle rounding or relabel working links.

F2 chooses a character/stat path; F3 chooses an ability. F4/F5 guide forward/back
from the character; Backslash/Shift+Backslash guide from the preview cursor.
View+X/Y/A/B mirror F2/F3/F4/F5 and LT/RT mirror cursor backward/forward. The
October18 FIFO repair aligns both controller paths with the keyboard's native
return phase; it preserves the intentional difference between pawn and cursor.
These commands describe routes; they do not move the pawn or activate nodes.

`sphere_jump.cpp` provides F6's node-number edit dialog on a separate Windows UI
owner. It validates current Grid/context, range/native mode and defers the native
cursor operation to its approved owner. UI root/child focus is excluded from
game hotkey capture. Other F6 contexts remain independent.
The saved `sphere_node_numbers` preference defaults On. Off omits the ordinal
from routine labels. If the native arrow selector cannot directly reach the next
node, orientation and route guidance still announce the number to enter with F6.

See [Grid controls/directions/F6 evidence](../../tester_report_20261015.md),
[owned capture and pipeline](../../threading_audit_20261012.md),
[current controller report and limits](../../dylan_reports_20261018.md), plus
`sphere_fixture.cpp`, `sphere_sections_followups.inc`, `sphere_owned_followups.inc`,
`grid_native_replay.inc` and `input_dialog_focus_fixture.cpp`.
Run `--sphere`, `--readers`, `--input`, `--controller` and the dialog fixture for
changes across these boundaries. Extend layout/data/guidance coherently; never
infer missing direction errors by altering99% working navigation speculatively.
