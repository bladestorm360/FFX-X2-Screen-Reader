## PRs 49 through 73 and FFX-2 development

The owner approved integrating the reviewed scope and accepting the
contributor's existing testing. This checkpoint uses the combined build and
targeted integration checks. FFX is uninstalled on the development host.

- #49 through #63 and #67 integrate scoped reachability, trial key and exit
  identity, Escape and controller Help, pedestal assistance, arrival feedback,
  wall cues, push bindings, and build changes. Trial keys stay reserved during
  a pending field snapshot only in a known trial room. Idle contact results
  keep the native room and gate identity.
- #64 restricts the moving-target fallback to actual horizontal NPC motion and
  preserves short-range facing. #65 adds a default-Off camera change cue in
  Navigation. An active route keeps its own cue. A standalone cue announces the
  cut without reusing a previous destination's position.
- #66 first adopted manual boarding, call-point and rail-direction guidance.
  The owner subsequently approved automatic junction Confirm for an explicit,
  cancellable ride. The scoped implementation retains the intended objective
  through the original ride and checks the original prompt owner before
  injecting Confirm. The focused Bevelle, pedestal, Zanarkand and F8
  context checks passed. The final x86 game proxy was relinked and its
  DirectInput export verified. The separate local launcher adapter
  could not link because its SDK library `MSCOREE.lib` was unavailable.
  No in-game confirmation is recorded for the final integration.
- #71 uses a normalized optional-hook fingerprint for the qualified Steam
  image. The ordinary wall-contact path remains available without the hook.
  The owner closed #72 in favor of context-gated F8. The FFX mod menu opens
  only at the title, in the interactive field or in supported native menus.
  Movies, attract playback, startup and loading retain native input.
- #75 adopts the mouse-only compatibility path. The inert mouse is available
  only while the game handles a synthetic device from a complete mouse-less
  DirectInput enumeration. Windows gets the creation request first. The x86
  startup suite passed with real device, failure, callback and forwarding
  cases. Confirmation with Mouse Keys off on the desktop in #69 is pending.
  The owner subsequently requested the keyboard revision from the same PR.
  [Window-keyboard compatibility](features/runtime/index.md#startup-without-a-raw-keyboard)
  uses the cooperative window's key and focus events, preserves native
  errors, and retains the native keyboard until an acquisition needs the
  window stream. It preserves short taps without polling all Win32 keys.
- #73 integrates Macalania sphere approach, release and completion behavior
  with existing interruption and arrival handling. A guide read can arm the
  bridge cue. The native completion query owns its consumption. Ramp shortcuts
  use a bounded proof against the original portal sequence.

FFX-2 main story and Last Mission are both full public release targets. The
[#68 startup foundation](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/68)
stages separately from FFX and Will and uses its own settings file. It
distinguishes the two FFX-2 modes after the native load. Later mode-specific
readers and accessible player installation belong to their own milestones.
The [FFX-2 merge plan](https://github.com/bladestorm360/FFX-X2-Screen-Reader/issues/48)
tracks the order for those submissions.

The bounded x86 build at `323a919` staged the FFX-2 DLL and left the two
normal FFX DLL paths unchanged. An FFX-2 build with the normal deployment
flag was rejected before building. The existing focused FFX-2 boot, input
and settings checks passed, along with navigation cues and Auto walk.
The navigation checks used the current combined source. The x86 build
digest and command receipts are retained next to the external PR review
under `Analysis/FFX/PR-review-49-73`.

## December28 FFX-2 title and menu hand-merge

The owner approved small, independently testable opt-in FFX-2 submissions
against master in [issue #48](https://github.com/bladestorm360/FFX-X2-Screen-Reader/issues/48#issuecomment-8148079525).
Main story and Last Mission remain separate release tracks. #74 includes
main-story title, top menu and system menu focus, F11 row help, and Last
Mission title speech. The hand-merge uses source-safe hook fingerprints and
mode-qualified readiness. Menu focus and repeat retire with their context.
See [the runtime feature record](features/runtime/index.md#opt-in-ffx-2-title-and-menu-speech).

The exact FFX-2 executable checks, installed Will playback and captions, and
gameplay confirmation remain pending while the owner reinstalls the games.
The normal release and the opt-in build have separate staging paths.

## December17 Besaid destination filter

The owner approved hiding destinations until their native prerequisites open
when Hide unreachable destinations is enabled. The current checkpoint covers
the Besaid entry glyph, door glyph, corridor, sphere door and hidden recess,
plus their gated sphere and treasure rows. With the setting off, the same rows
remain available under normal list rules. The puzzle guide retains its own
current-step instructions. The full set of paths and progression gates in
other maps remains outside this checkpoint.

The retained `bsyt0100` script binds the entry glyph to W37, the corridor
door to W38, the sealed sphere door to W40 and the hidden wall recess to W42.
The last three transitions open native collision groups 48, 49 and 50.
W45 and W46 reveal the Besaid Sphere recess and the Destruction Sphere chest.
The collector already captures each corresponding room flag. The scene
builder gates the qualified destination by its own prerequisite. Navigation
retains the row and computes ordinary route information from the live mesh.
The optional list filter applies the gate even if the guide currently names
the target. A room-state or activation change retires old matching verdicts.

The x86 destination-order and scene replays passed. The scene replay tests
the retained script's real worker identities against controlled state changes,
with the setting off, with a guide target selected and on trial re-entry. The
retained 979-triangle bake and production route dispatcher reached the door
recess from two positions after wall 48 opened and the modeled W42 interaction
box from both native return positions after wall 49 opened. The route to the
Destruction Sphere became available after wall 50 opened. The earlier report
of failed W42 interaction guidance is still pending a player-side replay of
its exact pose and live interaction state. The test modeled the talk range and
checked the collision and interaction endpoints. The game is uninstalled.
Evidence and reproduction commands are in `Analysis/FFX/BesaidFilter-20261217`
outside the source tree.

The verified payload was published as the requested same-version replacement.
The release record identifies the replacement commit, exact ZIP and original
tag. The scoped list change is complete. The previous gameplay report for the
W42 interaction remains a separate confirmation item.
[1.0.4 refresh](release.md#release-104-refresh--december-17-2026).

## December15 hand-merges and version 1.0.4

The owner approved integrating the reviewed parts of PRs #34 through #47
and compiling the next local release package. The latest published version
was 1.0.3. The game is uninstalled. Verification uses the contributor's
gameplay observations and local offline checks. Publication is separate.

| Request | Accepted scope |
| --- | --- |
| [#34](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/34) | Current Zanarkand panel guide and safe route preparation, with native movement fenced around interpreter calls. Scripted arrival requires contact with the exact activation tile when the game takes control and starts the pattern. |
| [#35](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/35) | Restore field control at the verified Bevelle reward return. Keep normal rail continuation and avoid a second reward after direct collection. |
| [#36](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/36) | Correct Free Search axes, sign and truncation. The signed axis uses the current game's language. |
| [#37](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/37) | Guard Besaid's persistent treasure flag with its current room prerequisite. |
| [#38](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/38) | Qualify worker-zero entry regions for the two exact Macalania reset tiles. |
| [#39](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/39) | Keep the native butterfly start handoff, verified names and reachable passage prerequisites. Preserve the selected target's identity and speak the required action after directions. |
| [#40](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/40) | Reuse the existing default-Off, localized index for native battle submenu lists. |
| [#41](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/41) | Localize the ordinary-field Shift+F11 response and preserve native bindings and context ownership. |
| [#42](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/42) | Capture drawn Arena counts and controls. The title's window lifetime survives a page/detail change while the worker is busy. |
| [#43](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/43) | Airship help, password editing, return to the same destination row, Al Bhed spacing and repeatable native caption lifetimes. Field-digit narration remains separate. |
| [#44](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/44) | Validate the portal and interaction solver optimization on retained game floors and existing event/interaction cases. |
| [#45](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/45) | Keep native inactive destinations visible with Hide unreachable enabled and preserve the current guide target. Generic events and authored names continue to use the existing reachability rules. |
| [#46](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/46) | Resolve Help against the saved field bindings and the fixed Sphere Grid trigger pair. Retain keyboard-only chords. |
| [#47](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/47) | Resolve offline tests through the external evidence root and prune restricted logs from the search. |

PR #44 passes a same-host x86 production-solver comparison against
`2c8c310`. The fixture uses retained game floors and entrances with
controlled talk zones at a comparable distance. Route points match exactly
across both builds and all 16 samples per case. On the 9,249-triangle Sanubia
floor, the cold call went from 23.83 to 15.96 ms and the median of the
remaining calls went from 24.05 to 6.74 ms. On the 12,307-triangle Calm
Lands floor, the cold call went from 48.88 to 23.01 ms, and the repeated
median went from 31.76 to 9.59 ms. This checks the route computation under
the bounded job. It does not measure live frame cost, request-to-speech time,
or the exact live Primer and Belgemine poses.

The first thirteen adopted requests were hand-merged on `master` and closed
with links to the integrated source. PR #43 was partially adopted. The initial
production checkpoint `017834dd1d1b54b638dacb425eb68a8830a99ed6`
passed the clean Windows run. Both retained native reader profiles exercised
all 180 hook sites. Both utility configurations passed the 384-case trial
flag matrix. The focused Arena check kept title, row and footer in order across
a page reset with the speech worker held. The offline extraction suite passed
six tests and reconciled all 3,189 production map identities. The contributor's
gameplay verification predates this integration. The integrated build awaits
gameplay confirmation. [Windows run](https://github.com/bladestorm360/FFX-X2-Screen-Reader/actions/runs/49670127651).

On December 16, the owner directed the partial hand-merge of PR #45 and
publication of 1.0.4 once all outstanding PRs had been integrated and closed.
The contributor had already closed #45. The follow-up adopts the inactive-row
behavior through the existing reachability filter. It uses the copied native
inactive flag and keeps the existing script-part, worker and action matching
for the guide target. The fixture covers inactive exits and seals, a generic
progression trigger and an authored recess. The existing Besaid guide-recess
route gap is outside this list behavior change. The contributor's live checks
were on the original proposal. [PR #45](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/45).

The source checkpoint `76624a4` is on `master` and recorded on the closed
PR #45. All fourteen requests are closed and GitHub had zero open requests at
publication. The local package was rebuilt with this follow-up and published
as Latest after package verification and clean Windows CI. The checkpoint is
complete. [Final release verification](release.md#release-104--december-16-2026).

## November24 pull request review hold

**Documentation only until the user lifts the hold.** A specific PR change,
hand-merge, build or deployment may proceed when the owner explicitly approves
it. The merge of PR #20 and the approved hand-merges of PRs #21 through #33
are recorded below.

Review one PR at a time in conversation with the user. Explain the current mod
behavior, the evidence for the reported gap, the proposed changes and their
dependencies, and what players would notice. Ask the user which pieces to keep
or revise for a later hand-merge. Work through follow-up questions on that PR
and record the exact decision before moving to the next. The user directs the
review order. A recorded decision defines the approved scope for later work
after the hold is lifted.

The owner confirmed that FFX is uninstalled and put local deployment on hold
for this review session. Finish the fixes in an accepted PR as part of its
integration. Correct a proposed mechanism during integration when it conflicts
with a project requirement. Close the PR after its verified landing.
Follow the [repository guidance](../AGENTS.md) for the adoption label and
landing-commit comment. Record the result for each review, including any
outstanding proposals kept open by the owner.

GitHub uses **Hand-merged** for completed hand-merges and **Partially adopted**
for earlier selected integrations. The PR comments link each landing commit.

- **Blitzball fix already covered.** The owner directed closing PR #1 because
  release 1.0.2 already ships the adapted fix. GitHub closed the PR without a
  merge. [PR #1](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/1),
  [implementation and verification](features/puzzles/minigame_completion_20261020.md#ownership-bounds-cancellation-and-recovery).
- **MIT license proposal stays closed.** The owner reviewed PR #2 and directed
  leaving it closed. No license change was approved.
  [PR #2](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/2)
- **Clean-clone build and CI integrated.** The owner approved the revised PR #3
  and the same practice is now required by the shared accessibility template.
  The hand-merge reached `master` at `2f9da1f`. It stages by default, retains
  guarded deployment and resource limits, and distinguishes public checks from
  full local suites. The fresh-checkout x86 build and public native and installer
  suites passed locally and in Windows CI. The full local installer suite passed
  807 assertions with the locked PRISM runtime. Defender scanned all seven
  staged files with no detections reported. GitHub closed PR #3 after verification.
  [PR #3](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/3),
  [Windows CI run](https://github.com/bladestorm360/FFX-X2-Screen-Reader/actions/runs/45919818678),
  [developer build and CI](release.md#developer-build-and-ci),
  [local verification](../../Analysis/FFX/CleanCloneCI_20261126/verification.json).
- **Field menu speech hand-merge.** The owner approved blank-cell speech,
  reopened Save/Load and Yes/No focus, and optional field list indexing in
  PR #4. The hand-merge at `199fd8f` uses the verified native opening and
  cancellation boundaries. Fixed scope keeps the existing menus, F8 default
  and deployment guard. The previous source reproduces the duplicate in the
  focused x86 fixture. The candidate passes all 463 checks, including immediate
  reopen on the same row, equal text on separate rows, popup replacement and all
  eight UI locales. Both retained 173-hook reader profiles pass. Hosted Windows
  CI passes the x86 release build and both public test suites. Across 64
  synthetic opening episodes, announcements decrease from 128 to 64. Combined
  native callback time is 0.252 ms before and 0.163 ms after across those
  episodes. Across 1,000 idle callbacks it is 0.357 ms before and 0.349 ms after.
  The fixture uses controlled capture and speech output. Game and audio
  response remain unmeasured. The owner confirmed the game is uninstalled.
  GitHub closed PR #4 after the verified hand-merge. PRs #1 through #4 are
  confirmed closed.
  [PR #4](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/4),
  [field menu behavior](features/menus/index.md#field-item-focus-and-system-popups),
  [Windows CI run](https://github.com/bladestorm360/FFX-X2-Screen-Reader/actions/runs/45924950918),
  [local verification](../../Analysis/FFX/MenuSpeech_20261126/verification.json).
- **Settings-write protection.** For PR #5 the owner approved skipping
  unchanged settings saves and protecting Accessibility writes while keeping
  the existing INI format. The game and launcher share the settings file, so
  their workers serialize publication and apply only changed keys to the latest
  existing file. The focused checks cover unchanged writes, first save,
  replacement refusal and retry, existing controller and unknown keys,
  game/launcher-style writer contention, and ANSI and Unicode files. The
  pre-change fixture reproduces the unnecessary write. The settings and F8
  accessibility fixtures and hosted Windows build and tests pass at `b6f3af8`.
  The owner directed keeping PR #5 open for the remaining proposals.
  [PR #5](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/5),
  [settings persistence](features/runtime/index.md#input-and-settings),
  [Windows CI run](https://github.com/bladestorm360/FFX-X2-Screen-Reader/actions/runs/45931170481),
  [local verification](../../Analysis/FFX/SettingsWrite_20261126/verification.json).
- **Windows message recovery and Japanese-106 punctuation.** After rereviewing
  PR #5 at `b366a2b`, the owner approved the selective integration. A message
  callback uses its captured parent's identity, so a skipped return can no
  longer leave a counter suppressing future hotkeys. DirectInput normalizes
  type-7 scan codes before active-layout translation. The x86 `--input`,
  `--abi`, `--threading`, `--tail` and `--native-actions` checks passed. The
  preference behavior and format follow the earlier settings integration.
  On the PR head, `--overflow`, `--hook-batch` and `--retirement` passed their
  supplied scenarios. Two additional offline cases reproduced gaps. In the
  input fixture, insert a state read with W still held after opening the menu
  and before delivering W's buffered release. The game loses that release.
  In the controller fixture, after the stale exclusive frame masks held A,
  supply a new raw B press without publishing a fresh SDL frame. B reaches
  the game. The following checkpoint resolves these gaps and finishes PR #5.
  [PR #5](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/5),
  [input behavior](features/runtime/index.md#input-and-settings).
- **PR #5 stability completion.** Input ownership now distinguishes a game
  press that the menu temporarily drains from a press captured by the mod.
  Mixed state/buffered reads and Windows messages preserve game-owned releases.
  Both native controller routes keep captured controls through release and
  neutralize newly pressed controls during stale modal frames. An untracked
  load recovers on its owner's proven stack unwind or thread exit. Optional
  target failures preserve the installed subset when shared dependencies are
  intact. If applying the batch fails, dispatch remains disabled and existing
  hook storage stays resident. Reset retry uses the retirement worker's
  reclaimed-capacity publication or the next native PInput update after an
  exception. Memory reads check page protections without changing them.
  Focused x86 input, controller, overflow, batch failure, retirement, ABI,
  threading, tail, native-action and speech checks passed. Both 176-hook reader
  profiles passed against retained evidence. The synthetic
  median for 4,096 scalar reads rose from 0.033 ms to 2.706 ms under the
  bounded runner. This measures the read helper on a controlled address set.
  Actual gameplay responsiveness remains unmeasured.
  [PR #5](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/5),
  [runtime behavior](features/runtime/index.md).
- **Installer keyboard and text fixes only.** The owner approved the keyboard
  and literal-symbol fixes from PR #6 and directed closing it after verification.
  Setup retains the existing DLL/ASI cleanup policy for migration from the prior
  registry-based accessibility mod. Players install or reinstall other mods
  afterward. Public and full synthetic installer suites passed, including the
  migration coverage, and Windows UI Automation verified exact dialog text.
  [PR #6](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/6),
  [setup behavior and evidence](windows_installer_20261007.md#setup-keyboard-shortcuts-and-dialog-text).
- **Mod safe list.** After PR #6 closed, the owner approved opt-in per-file
  protection in setup. The default migration and conflict checks still apply.
  Offline installer suites and embedded short- and long-path verification
  cover protected, unlisted and revoked files. Deployment remains on hold.
  [Setup controls and evidence](windows_installer_20261007.md#mod-safe-list).
- **GitHub-only setup.** The owner directed a reusable installer with GitHub
  hosting the release payload and no offline bundle. The same setup installed
  and upgraded synthetic releases while preserving the safe list. It installs
  the README and skips payload downloads when the version matches. Publication
  and deployment are outside this checkpoint.
  [Update controls and evidence](windows_installer_20261007.md#github-updates).
- **Auto walk feedback and destination browsing.** The owner approved adapting
  PR #7 using native events and the shortest practical frame-based boundary
  where needed. The retained Ghidra bodies at VAs 871980 and 871A50, the
  Common 005E and 005D Atel entries, and message mode at VA 86C840 establish
  the native control and dialogue boundaries. Normal control takeovers release
  movement immediately and leave speech to the game. Ordinary arrivals use
  the collision-checked interaction route and face once on the next native
  update. One missing complete field observation pauses steering, and the next
  complete observation decides whether the route resumes or retires. List
  indexing uses agreement between complete observations. The filter preserves
  interaction rows and guide targets, and cached verdicts require the same
  route facts and player pose. Co-located objects with different native owners
  remain separate. Offline x86 coverage includes gate and pedestal approach,
  route loss and recovery, camera cuts, route speech, reachability, and SDL wall
  tones. Both 173-hook reader profiles pass, along with the retained Besaid
  collision gate, Gagazet cross-water geometry and ATEL interaction checks.
  Gameplay confirmation remains pending for the reported trial rooms and
  responses to real camera transitions. Local deployment remains on hold.
  [PR #7](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/7),
  [navigation behavior and test scope](features/navigation/index.md#movement).
- **Trial guide sphere undo.** The owner approved the part of PR #8 that can
  be verified offline. The hand-merge uses exact held-sphere, source, socket
  and doorway facts for Besaid and for the opening sequences in Kilika and
  Djose. The Besaid pedestal remains required after the treasure reveal and
  after chest collection. Kilika's native removal and Djose's native clearing
  of both door slots preserve legitimate progress. Later actions with
  ambiguous shared state, reset and lift transitions, and Bevelle's rail
  retain the current manual or checkpoint guidance. No gameplay or deployment
  took place. The three original EV hashes, 18 worker-zero declarations and
  24 source event assertions agree with the retained archive. The utility
  regressions pass in both development and release configurations and cover
  all six trial guides. Both 173-hook reader profiles pass.
  [PR #8](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/8),
  [guide behavior and source evidence](features/puzzles/index.md#manual-guide-sphere-transfers).
- **Battle target HP/MP preview.** The owner approved the PR #9 hand-merge
  using the accepted command on the active native target window. The retained
  89A2A0 body establishes the command field, and 79A4C0 establishes which
  command namespaces contain full records. Same-target turns and command
  changes refresh the preview. Equipment, Change and Summon rows keep their
  own detail paths. The baseline reproduced MP instead of HP for Potion after
  a weapon highlight. Both 173-hook x86 reader profiles pass the new HP/MP,
  window retirement and same-target turn cases. Gameplay and deployment remain
  on hold.
  [PR #9](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/9),
  [native ownership and evidence](features/battle/hp_sources_20261021.md#battle-target-preview-command).
- **Developer warp flag cleanup.** The owner approved the PR #10 hand-merge.
  The retained native warp body (VA `0086fed0`) establishes the forced-jump
  bit and its normal clear. The map-request hook can skip completion after a
  fault. The warp action now cleans up the bit it set on the active controller
  after a successful flag read. Preparation also requires a successful read.
  The baseline reproduced the fault after the map-generation change.
  The focused x86 fixture passed 15 checks, including failed reads, changes to
  other bits and controller replacement. The archive-backed Gagazet,
  Macalania and all-six-trial regressions passed in development and release
  utility builds. The actual native-action adapter fixture also passed its
  stale cancellation, loader concurrency and exception recovery checks.
  If a native fault has already disabled player control, this cleanup cannot
  restore it. Gameplay and deployment remain on hold.
  [PR #10](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/10),
  [developer warp behavior](features/distribution/index.md#developer-utilities).
- **Field availability and menu rejection cues.** The owner approved the
  PR #11 hand-merge for localized field labels and a default-Off cue under
  F8 > Miscellaneous. The native grid usability byte controls the row label.
  The spoken cue follows verified field and manual battle menu rejection
  handlers. The original battle sound wrapper is also used by Tidus's
  Overdrive, which retains its separate cue. The initial hand-merge deferred
  the proposed battle check because it can rebuild live battle lists. The previous Yes/No
  fix is covered by PR #4. The 804-check menu fixture, F8 accessibility
  and settings persistence checks passed. Both offline reader profiles
  exercised the menu sound call edge, localized cue and exclusions for
  Tidus's timing, automatic battle and field overlays. Gameplay and
  deployment remain on hold.
  [PR #11](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/11),
  [native menu behavior and ownership](features/menus/index.md#field-availability-and-menu-rejection-cues).
  The owner subsequently requested battle row labels too. The follow-up
  observes the game's already-computed render result. It adds the localized
  suffix for a greyed row and keeps hidden rows silent. The setting still
  controls the separate rejected-action cue.
  The retained reference machine code establishes both call edges and their
  window, row and result registers. The real adapter fixture proves register
  and result preservation. Its bounded 4,096-call synthetic run took
  0.012 ms before and 3.501 ms with observation. Game and audible response
  remain unmeasured. Both 176-hook offline reader profiles pass greyed and
  hidden rows, same-row availability changes, repeated names on distinct
  rows, stale window rejection and optional-cue regression checks.
- **Retired runtime and contributor docs.** The owner approved removing
  the old Frida runtime and 0.5 setup scripts from PR #12. The current native
  build shortcut, offline research tools and full debugging record were
  retained. The contributor guide and architecture records describe the
  stage-only default, Windows CI, and GitHub updates with the mod safe list.
  Offline checks covered the build shortcut, 21 documentation links, the
  exact debug record, and the retained ATEL, navigation, minigame and
  six-trial tools. All 200 public installer assertions and the x86 setup
  build passed. Local deployment remains on hold.
  [PR #12](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/12),
  [contributor guide](../CONTRIBUTING.md).
- **Sphere Grid speech.** The owner approved all four changes from PR #13.
  Native code at `A44F27–A44F35` stores the rounded preview cost at grid offset
  `+0x1161C`. The movement confirmation spends it and the level renderer draws
  the resulting balance. The prompt reads both values before Yes/No. Greyed-out
  spheres say “Unavailable” with the Use-list row. Empty nodes keep their native
  description on **I** and skip Autodetail. The new default-On node-number
  setting applies to routine speech. Guidance that requires F6 always says the
  exact number to enter. The added strings use the eight supported game UI
  languages. The bounded x86 Sphere Grid, accessibility menu, settings
  defaults and both 176-hook reader profiles passed. Native selector replay
  matched 13,320 Standard and Expert inputs in each profile, and F6 accepted
  node entry with number announcements Off. Local deployment and gameplay
  confirmation remain on hold.
  [PR #13](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/13),
  [Sphere Grid behavior and evidence](features/menus/index.md#sphere-grid),
  [remaining gameplay checks](features/verification.md#sphere-grid-speech).
- **Contextual mod help.** The owner approved the PR #14 hand-merge with
  context priority, localization and native binding protection. Shift+Slash
  uses the native input return with the current keyboard layout and both
  configured binding slots checked. The shortcut stays exclusive once claimed.
  Escape takes priority over the underlying game screen. The Sphere Grid
  planner and Wakka's reel picker speak through their existing menu owners.
  Separate trial lists and command-specific availability checks keep the
  spoken keys accurate. The F8 Help row works on keyboard or controller
  independently of the shortcut. Bounded x86 checks passed for input pressure,
  F8 Help, Sphere Grid planning, speech capture, 804 menu speech cases, both
  176-hook reader profiles, all ten retained Wakka variants and the virtual
  SDL controller. Local deployment and gameplay remain on hold.
  [PR #14](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/14),
  [help behavior](features/menus/index.md#contextual-mod-help),
  [remaining gameplay checks](features/verification.md#contextual-mod-help).
- **Battle target ailments.** The owner approved the PR #15 hand-merge with
  native party-list rules and Sensor or Scan visibility. Localized status
  text follows the current HP or MP preview. The existing graphics hook
  accepts the Doom counter when the native countdown draws all its digits.
  Retained renderer `8963C0` draws status labels on mode 2 and numbers on
  modes 0, 1 and 3. The numbers readout stays tied to the numeric page.
  Both 176-hook reader profiles passed, including group Sensor gating,
  Threaten and clipped, hidden and stale Doom graphics. The accessibility menu,
  804 menu speech checks and independent H status worker also passed.
  Local deployment and gameplay remain on hold.
  [PR #15](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/15),
  [battle target behavior](features/battle/index.md#commands-and-event-speech),
  [remaining gameplay checks](features/verification.md#battle-target-ailments).
- **Repeat shortcut.** The owner approved the PR #16 hand-merge with safe
  native input ownership and localized Help. Plain L repeats the most recent
  game or navigation announcement through the existing queue. The physical
  press stays with the selected owner through release, including when the
  mod queue is full. Modified presses, text entry and configured native
  bindings keep their established ownership. The F8 menu, Sphere Grid
  planner and Wakka's reel picker allow repeat without changing their selection.
  Bounded x86 input, accessibility menu, sphere and speech checks passed,
  including a verbatim replay while Help was active. Both 176-hook reader
  profiles and all ten retained Wakka variants passed. Local deployment and
  gameplay remain on hold.
  [PR #16](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/16),
  [repeat controls](controls.md#mod-controls),
  [remaining gameplay checks](features/verification.md#repeat-the-last-announcement).
- **Cloister guide progress and Djose navigation.** The owner approved all
  functional fixes from PR #17 and asked to preserve the mod's labeling and
  spoiler boundaries. The integration includes later trial progress, late
  starts and rewind, both Djose gap approaches and the lift, Bevelle and
  Zanarkand sphere target corrections, and both F8 guide fixes. Native pose and
  control updates drive the interaction handoffs. The guide and navigation list
  use type-only chest labels and concise recess names. The guide keeps routing
  by the exact native worker.
  The contributor reports playing the complete Djose route and retesting steps
  1–19 after the final changes. The PR records Bevelle rail, Zanarkand rewind and
  exit wording as gameplay gaps. Both x86 utility profiles pass the all-six
  guide replay against retained game assets. The x86 reader profiles, F8 menu,
  navigation audio, pedestal, Auto walk and input fixtures also pass. Catalog
  verification covered 397 scripts and confirmed changes only in the six trial
  catalogs. The game remains uninstalled.
  [PR #17](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/17),
  [guide and navigation behavior](features/puzzles/index.md#checkpoints-and-later-guide-steps).
- **Review coordination.** Issue #18 proposed an order for the existing PRs,
  listed drafts awaiting gameplay checks and asked about reviewing one at a
  time. GitHub records it as completed. [Issue #18](https://github.com/bladestorm360/FFX-X2-Screen-Reader/issues/18).
- **Thunder Plains warning recovery.** The owner approved PR #19 with an exact
  native tick-zero restart after a strike window has advanced. The same-count
  fixture uses the original input query range of ticks zero through eleven
  in both retained map scripts. It verifies a warning once per window, optional
  Auto dodge after a miss, and rejection of nonzero counter reversals. The
  bounded x86 lightning fixture passed. The contributor's game run observed
  advancing bolt counts, so it did not reproduce the same-count failure.
  [PR #19](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/19),
  [lightning controls and evidence](features/puzzles/index.md#minigames).
The Free Search location-list report remains separate from the completed
Proceed? fix. PRs opened after the approved review queue await individual review.

### November30 approved hand-merges

The owner approved the ten reviewed contributions from blindndangerous. The
adaptations below retain native event ownership, displayed information,
installer cleanup, saved settings compatibility, spoiler-safe names and the
existing deployment hold.

| PR | Landing commit | Integrated behavior |
| --- | --- | --- |
| [#21](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/21) | 81dfbc8 | Isolated settings tests, restored battle fixture state and separated the qualified reference and Steam HP replay inputs. |
| [#22](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/22) | 0d383f0 | Ctrl+Shift+F12 toggles the mod at the native input boundary where supported. Native resource lifetimes and previously captured press/release pairs remain valid while off. |
| [#23](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/23) | f2fad6d | Battle readouts follow the rendered context. Sensor still speaks visible enemy vitals and conditions. Party target maxima require the accepted HUD draw for the same actor and window. |
| [#24](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/24) | 99605f4 | Reader chords preserve Auto walk, the route command stops it, and native battle/field transitions can resume the same uniquely identified destination. |
| [#25](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/25) | 67228e8 | Optional clock bearings include height. Route speech uses compass words and preserves accumulated bends. |
| [#26](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/26) | 79fb48b | Short retry cues name relevant keys and distinguish queue pressure from unavailable navigation. |
| [#27](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/27) | 40b18b7 | Catcher uses the original edge, trainer and opponent finish entries. A partial request can continue once at a qualified native input return, keeping earlier effects one-shot. |
| [#28](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/28) | a67583e | Butterfly and Via speech omit hidden counts. Dive instructions retain the native control and destination guidance. |
| [#29](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/29) | 947f96a | The native defeat presentation speaks a localized Game Over once. Battle teardown retires stale events. |
| [#30](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/30) | 938716c | Djose guide paths settle inside the intended recesses. True socket arrivals can speak the pedestal side. The committed plunge remains native-owned after the push key is released. |

The native owners use the existing events for toggle, battle return, retry,
and plunge completion. The bounded x86 reader fixtures passed for the
reference and installed profiles at 177 hook sites, including native battle
outcomes, visible vitals and field navigation. Both profiles used the retained
263-byte reference HP apply body. No qualified 371-byte Steam artifact was
available for the alternate replay. PR #21's HP changes are confined to the
offline fixture and preparation script. The game retains its original damage
and healing routines. The native race replay covered nine
archived activity variants, all four training courses, partial request refusal
and stale retirement. All six trial guides passed the development and release
regression fixtures. Deployment and gameplay on the integrated build remain
outside this review session.

### November30 additional hand-merges

| PR | Landing commit | Integrated behavior |
| --- | --- | --- |
| [#31](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/31) | 095110c | The three puzzle generators stage candidate headers and check the entire output set before writing. Maintained headers require an explicit override. Current Bevelle data remains in use. |
| [#32](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/32) | cd8e36d | Resume follows confirmed native Escape visibility. Only the associated late opening press preserves speech. Reopen replay belongs to the same menu and movie. Native focus can still speak if the opening capture is refused. |
| [#33](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/33) | c6e4cc1 | Both verified Via Purifico exits retain their numbers and use native area names. The route wording previously landed in PR #25 and retains its cumulative-bend checks. |

Nine generator tests and all three command-line checks passed. The offline
input, menu speech and both x86 reader profiles passed, including Escape
opening, closing, queue refusal, movie replacement and the two exact passages.
All six Cloister guides passed in the development and release regression
fixtures. The navigation geometry and route-format fixtures passed.
Gameplay remains unverified on the integrated build while the game is absent.

## November24 airship Proceed confirmation

Status: **complete / Closed** for source and offline verification. The user
authorized merging the confirmation fix if the failure was verified. The scope
is the focused native Proceed? choices. PR #20 at `f83c309` changes the existing
reader and adds an overlay regression. The prior source at `93129ec` fails the
focused x86 replay when both destination layers remain shown beneath the prompt.
The exact PR code passes 487 checks using the retained count helper and texture
setter, production capture and worker formatting, and controlled event and speech
boundaries. This exercises ordinary destination focus, both choices, all locale
values and underlying-layer visibility states, state changes and cancellation.
The bounded compile passes with warnings treated as errors. The contributor
reports live confirmation. GitHub merge `71caf7b` is in `master`.
The [offline receipt](../../Analysis/FFX/AirshipProceed_20261124/verification.json)
records the inputs and test limits. The permanent overlay case is in
`src/native/tests/airship_destinations_followups.inc`.
The game is absent locally, so local deployment and gameplay confirmation remain
pending. The separate Free Search list report is outside this repair.

## November24 workspace path migration

Status: **complete / Closed**. The active source is the repository beside
`../Analysis`, `../fahrenheit` and `../FFXDataParser`. Build and deployment
already use the shared development environment. The migration fixes paths in
offline tools, installer tests, Frida launchers, documentation and local
guidance. Dated raw receipts, generated caches and third-party trees retain
their original provenance. No production payload changed.

The tracked path scan found no retired-drive references. All 77 edited
Frida scripts parsed, both script-loading paths resolved from a different
working directory, and attempted capture inside Git was refused. The ATEL
extractor produced 14 annotation tables outside Git. Generated Ghidra commands
resolved the shared launcher. The 807 synthetic installer assertions and both
packaged install scenarios passed with a relative override and all 15 locked
PRISM hashes verified. The shared PRISM package directory was absent locally,
so the fixture used a verified copy from a retained installer test. No game
launch, capture or deployment was part of this check. Disposable test output
was cleaned. The prior source checkpoint is `d632776` on `master`.

## November4 release1.0.2 — scope ledger

Status: **complete / Closed**. Original estimate45–60 minutes. The user's prepare-release
request authorizes the complete release procedure; preserve prior packages,
settings, completed work and source history.

| Field | Fixed scope and acceptance |
|---|---|
| Capability | Version1.0.2 containing the completed November1–4 navigation, shop, Blitzball, equipment overflow and controller fixes, plus existing installer hardening. |
| Milestones | Review source-matched evidence and current changes; update release metadata/player docs; canonical warning-free release build and guarded deployment; installer tests, final package/scans/install fixtures; content audit/commit/tag/draft download verification; publication and final record. |
| Boundaries | No new geometry bake, unrelated Closed-system changes, game launch/control/probe, Tester Logs/saves, real registry repairs, external scanner sample uploads or delegation. Two shared slots/2GB aggregate per process tree remain enforced. |
| Known limits | Actual gameplay/controller/audio confirmation remains user-side. No trusted signing identity; prior1.0.1 download detection is unresolved, with no threat/file/hash supplied. Exact fresh scans are recorded without claiming that report resolved. The user explicitly approved publication with these limitations documented. |
| Evidence and recovery | Existing HEAD e8c57490211ed3103fd98529a5aef03984470a8f, public v1.0.1 and all prior local packages retained. Current seven-file deployment and source526 record: Analysis/FFX/ControllerPuzzle_20261104/verification.json. New release receipts: install/release-1.0.2-20261104. |

Local release checkpoint:525 of526 prior native/launcher/test inputs are byte-
identical; only the release version header changes. Existing feature evidence is
reused by hash. The canonical warning-free x86 release build, startup forwarding,
actual final launcher adapters (eight languages/seven actions/64 settings
transitions),807 installer assertions,20 scan-gate cases,130 final-EXE dependency
assertions, actual final-EXE88/306-character install/reinstall,26 resources and
independent five-file ZIP/version/checksum checks pass. Both compiled profiles,
all seven scanned/staged/installed hashes, read-only PRISM and unchanged INI pass.
Defender4.18.26100.4/engine1.1.26100.4/definitions1.463.110.0 reports no detection
on the exact ZIP, EXE and all six embedded DLLs. Trusted signing is unavailable;
the old report remains unresolved. Current text and all1146 local Git blobs have
no game-source/asset candidate findings; indexed documentation coverage passes.

Preserved failed verification attempts are environment/harness limits, not
suppressed checks: the first installer fixture could not create a junction;
the host retry passed807 assertions but inherited incompatible PowerShell7
modules. The native-module host passes the complete suite. A custom launcher
wrapper omitted its synthetic FFX header; the existing canonical launcher
fixture passes against the final adapters. No production changes or extra
performance claims result. Git source/tag, verified draft and publication are
complete; the user explicitly satisfied the informed-decision boundary.

Reviewed source7387db8d8c4ce4ef0cae5f9835598ffc819af88f and annotated tagv1.0.2
(object12f743cc4924388401f28a214bf24aa816133684) are pushed and remotely verified.
GitHub draft433845958 contains one2,606,259-byte ZIP; asset709300423 server digest
and downloaded SHA256 match the local archive6e43b43beab82f98985d4e05eb9d23d7b1fcfc132056f6fb0632a50e8cc4e015.
Draft receipt: install/release-1.0.2-20261104/draft-verification.json. After the
explicit user reply “Publish1.0.2,” the same release/asset was published as Latest.
Anonymous public metadata and ZIP download match the tag, source, size and SHA256;
no artifact was rebuilt or replaced. Publication receipt:
install/release-1.0.2-20261104/publication-verification.json. Prior releases and
packages remain intact. No remaining release step or delegation; actual gameplay
confirmation and the historical download report remain separately documented.

## November4 controller puzzle guidance — scope ledger

Status: **complete / Closed**. Finite input/control maintenance; original estimate20–30
minutes including focused checks, canonical build, scan and guarded deployment.

| Field | Fixed scope and acceptance |
|---|---|
| Capability | In a supported field puzzle guide, Mod mode then L1/LB reads the same selected guidance as F11. Held input fires once and cannot reach native game controls. Existing mod-menu Home, ordinary native shoulder/Grid controls and eligible saved mod bindings keep priority. |
| Design and evidence | Default controller bindings have no LB field mod command; LB currently selects Home inside F8. Reuse mod_menu's actual guide availability and queued native-return F11 path with a context recheck. No command/INI ID migration or new guide producer. |
| Milestones | Connect the fixed fallback chord; verify real SDL bridge, existing saved binding priority, normal/menu/Grid/battle/focus/hold/pressure behavior and current guide availability; build/scan/guarded deploy with unchanged INI and source-matched docs/evidence. |
| Boundaries | Controller routing, one exported existing availability predicate, affected fixtures/docs. No map baking/refactor, game launch/control/probe, installed asset investigation, Tester Logs/saves, installer/package/publication or delegation. All earlier Closed work is preserved. |
| Map question | Advisory comparison only. More immutable floor/adjacency/spatial preparation might reduce repeat decode/index work, but no additional source-matched speedup is demonstrated. Prior smoother measurements54–390ms→5–22ms are throttled component samples, not game/audible lag. Existing movement-driven reachability cache invalidation and full pipeline cost remain distinct measured-work candidates, not authorized changes here. |
| Bounds and closure | One bounded press/context check and one existing64-command FIFO admission; no new hooks, worker pointers, Native waits or physics simulation. Default2GB/two shared slots/one worker/bounded CPU for expensive work. Close after affected checks/current output, warning-free build, exact-payload scan and installed hashes; actual controller/audio remains user-side. |
| Recovery | Prior accepted DLL9e6efb7b8b02859c0b13a44c2f6cfdb7ffbfa66e2555763398adb48e9dfce884 and Analysis/FFX/SetupOverflow_20261103/verification.json. Preserve all prior dirty changes. Evidence target Analysis/FFX/ControllerPuzzle_20261104. |

The connected shortcut passes real SDL/XInput and both native decoder tests,
F8 Home, Grid shoulder handback, repeated/held/queue-pressure cases, eligible
saved-binding priority and delayed guide/menu/Grid/battle cancellation. The
actual menu predicate passes Cloister/Via/Gagazet/ordinary-field and native-owner
cases, and existing F11 selected/expected semantics remain covered. SDL-owner
and input queue/DirectInput regressions pass. The final menu host initially
lacked the newly required nativeGameThread fake; explicit owner state repairs
that test-only linker dependency and adds a foreign-owner refusal check.
controller-final.log's successful controller stage is retained separately from
that failed following menu link; menu-owner.log is the current successful host.
The canonical release build is warning-free; scan/deployment/coverage closure
are complete. No unresolved implementation loop or broader redesign is introduced.

Final closure: the warning-free canonical release-flavor build, real SDL bridge,
both native decoders, seven SDL-owner cases, current native-owner menu host and
input/DirectInput checks pass. This changes one bounded button-edge branch and
reuses the guide producer/64-command FIFO; no new performance or actual hardware/
audible-response measurement is claimed. Native callbacks still never wait.
Defender4.18.26100.4/engine1.1.26100.4/definitions1.463.110.0 reports no detection
on the exact seven-file payload. Both actual compiled profile/signature/operand
preflights and guarded deployment pass, all seven scanned/staged/installed hashes
match, INI bytes are unchanged and PRISM was verified read-only. Trusted signing
remains unavailable; no universal scanner/reputation result is inferred.

Installed DLL SHA25646b0a43f9a6fbb76c3eefe40f9545eaec62a4c10619dbadc06adba5975336be9;
final source/coverage/budget/test/scan/delivery record:
Analysis/FFX/ControllerPuzzle_20261104/verification.json. All earlier source work,
map geometry and Closed systems are preserved. No map bake, game/probe, saves,
Tester Logs, registry repair, installer/package, remote write or delegation.
Gameplay/controller/audio confirmation remains user-side under the short
[procedure](features/verification.md#controller-puzzle-guidance--november4).

## November3 Blitzball setup and equipment overflow — scope ledger

Status: **complete / Closed**. Fixed maintenance scope; original estimate
60–90 minutes. Prior uncommitted work and Closed subsystems are preserved.

| Field | Fixed scope and acceptance |
|---|---|
| Capability | Blitzball auto-win setting is available during team setup as well as active matches, independent of a single setup-script size/variant. User follow-up adds completion when the opponent takes possession first. Overflow equipment screen announces its native prompt, focused keep/discard list, selected equipment and visible detail; native selection/discard/confirmation remains player-controlled. |
| Evidence and unknowns | User-pasted tester report and requested PR1 inspection only; no Tester Logs authorization. Original availability required bltz0200/113266/seven workers, foreground identity/source bounds could reject completion, and W36 Action Commands required player possession. Retained W23 clock/layout/native result/overflow renderer contracts established; own November2 log contains no matching failure events. PR1 contributor reports both possessions tested, distinct from this session's offline evidence. |
| Milestones | One active system at a time: (1) setup availability plus unchanged auto-win safeguards and focused check; (2) overflow native contract, connected reader and initial/move/list-change/mark/confirm/exit tests; (3) affected combined checks, canonical release-flavor build, exact-payload security scan, guarded deployment and current docs. |
| Boundary | Existing settings/assistance semantics and menu/detail services; no unrelated redesign, new automation, game launch/control/probe, installed asset investigation, personal/tester saves, Tester Logs, installer/publication or delegation. |
| Bounds | Native owner copies bounded ready state/text; no waits, polling, content deduplication or worker-held engine pointers. Existing context/detail cancellation and aggregate25ms rule apply. Enforced two-slot2GB process-tree budgets for expensive work. |
| Coverage | Reuse complete feature index/audit and prior source-matched coverage. Update both affected feature topics, controls/status/verification and memory; record actual unrelated gaps separately if found. Gameplay and actual audible/frame responsiveness remain user-side. |
| Recovery | Source baseline e8c57490211ed3103fd98529a5aef03984470a8f plus preserved November1/2 uncommitted changes. Current installed DLL b69d5e192163432fcbb273356bca3c5da5d619d02fcbea1ec486729eb3664c24. Evidence target: Analysis/FFX/SetupOverflow_20261103. |

Milestone review: Blitz setup/foreground/clock production slice passes all24
retained setup/match variants and all9 original activity matrices. The overflow
reader passes both173-hook profiles, native phase/list/prompt/record bounds,
I/Autodetail and repeated-event/exit cases. New profile operands and menu/settings
checks pass. Native callbacks have no added waits/scan/polling; one opening-menu
scan is bounded500 workers. A complete production build found one C4456 local
name-shadow warning; it is corrected and the final warning-free build plus
final checks/scan/guarded deployment are pending. This is required integration,
not a redesign or reopened Closed subsystem. No unrelated coverage gaps found;
reuse the indexed explanatory audit for unchanged features. PR1 is adapted with
attribution, retaining membership checks and covering setup/possession scope;
no remote merge or write has been performed.

Final source-to-output closure: both complete173-hook reader profiles pass with
native window7 equipment-name substitutions,45 changed overflow episodes and1000
idle callbacks per profile. Native aggregates0.745/1.012ms, maximum0.028/0.042ms;
controlled capture-to-owned-output aggregates18.024/17.711ms. Idle Native totals
0.923/2.164ms versus disabled baselines0.287/0.832ms; no speech backlog. Full
fixture/drain overhead201/253ms is separately reported and is not game lag.
Blitz live-clock/member/foreground matrices, all24 availability resources/nine
original activities, shared utility dev/release, profile/menu/settings and the
warning-free canonical release build pass.144 native units/38 settings map to
current topics with no broken links; unchanged feature coverage is reused.

The exact seven-file payload passed Defender4.18.26100.4, engine1.1.26100.4,
definitions1.463.110.0 with no detection. The first sandbox CIM status query was
denied; the preserved host-access retry passed with protections unchanged.
Closed-process guarded preflight/deployment/installed preflight pass; all seven
scanned/staged/installed hashes and unchanged INI are verified. PRISM was checked
read-only. Installed DLL SHA2569e6efb7b8b02859c0b13a44c2f6cfdb7ffbfa66e2555763398adb48e9dfce884.
Final source, budget, test, scan, deployment and coverage receipt:
Analysis/FFX/SetupOverflow_20261103/verification.json. No budget exception,
delegation, game/probe, saves, Tester Logs, registry repair, installer/package or
remote write occurred. Actual game/input/results/audio responsiveness remains
the user's gameplay check. This closes these supported boundaries; further
refactoring requires a scoped human follow-up. Prior Closed work remains intact.

## November2 shop descriptions and extra information — scope ledger

Status: **complete / Closed**. Implementation, offline verification and guarded
deployment are complete for the user-expanded description/U/independent-setting
slice, within the expected60–90-minute checkpoint. Gameplay confirmation remains
pending. All previous uncommitted work is preserved; the Mushroom Rock private
smoother remains Closed and unchanged.

| Field | Fixed scope and acceptance |
|---|---|
| Capability | Shop Autodetail and I read selected equipment modifiers/empty slots first, then the visible compared character. U reads the visible comparison pane (character HP/MP and currently equipped gear/abilities). A default-Off independent Automatically read extra info setting sits directly below Autodetail and reads that extra pane automatically. I/U always permit manual rereads. No calculated deltas or hidden character/stat data. |
| Producers/evidence | Latest host own log35166bytes, November2 08:39–08:40 Baroque Sword/Ductile Rod examples; user screenshot shows header character/HP/MP, current gear/abilities and selected modifiers. Retained native8D85F0/8D8A70 renderer facts confirm panel/owner/type/empty-equipment conditions and no stat deltas. Source cause: ready_game_text.cpp::planShopEquipmentDescription combines all panels into the I/Autodetail description. |
| Milestones | All complete: source/log/screenshot/native-renderer contract; connected selected-description ordering, copied extra context, qualified U and independent persisted setting; all four automatic combinations,32 manual repeats, visibility/owner/close/cancellation/order, stable setting IDs/keys and menu order. Both173-hook reader profiles, input ownership, warning-free native/launcher release build, exact-payload scan and guarded deployment pass. |
| Boundary | Shops/ready game text/legacy helper, one TextPlan receiver slot, existing qualified input chord API, settings/menu metadata and focused tests/docs. No new native hook, UI polling, game launch/control/probe, Tester Logs, personal saves, installer/publication, comparison calculation, new controller mode or unrelated refactoring. |
| Bounds | Existing bounded selection events/128-node ready TextPlans, fixed copied metadata and one current worker-owned extra buffer; Native only copies ready facts. No Native waits/formatting/pointer handoff. Retire on selection/context/epoch change; U never dereferences a stored native window. Use enforced two-slot2GB tree budgets, one worker, below-normal priority and bounded CPU for all expensive checks/builds/scans. Cumulative25ms requirement and honest offline/gameplay distinction retained. |
| Evidence | [Behavior, ownership and verification](features/menus/shop_details_20261102.md). Eight shop events total0.144/0.216ms Native across the two fixture profiles, maximum0.020/0.043ms; capture-to-owned-output totals4.570/5.023ms. Controlled getters/native mutation/queue/sink; real game/PRISM/audible timing unmeasured. Seven scanned/staged/installed hashes and unchanged INI verified; Defender reports no detection, trusted signing unavailable. |
| Done/closure | Closed for the documented shop description/U/settings boundary. Production selection→Autodetail/I/U/settings is connected; displayed-only/modifier-first order and automatic/manual independence verified,38 settings with previous37 IDs/keys preserved, affected docs current. Actual game/keyboard/audio confirmation remains user-side. Further refactoring requires a human-user-triggered scoped follow-up. |
| Recovery | Baseline e8c57490211ed3103fd98529a5aef03984470a8f plus preserved Mushroom Rock changes;523 source/test inputs and all exact input/build/test/log/screenshot/scan/deployment records in Analysis/FFX/ShopDetails_20261102/verification.json. Deployed DLL b69d5e192163432fcbb273356bca3c5da5d619d02fcbea1ec486729eb3664c24. Geometry hash3927dc16a121975df300aec9697407131b6947904873ad1ee17c9e6f58fd1b64 unchanged. No rollback/commit/push/installer/publication. |

## November1 Mushroom Rock lag investigation — scope ledger

Status: **complete / Closed** for the user-requested fix/deploy follow-up.
Implementation, offline verification and guarded deployment are complete;
gameplay/frame/audible confirmation remains pending. "Fix and deploy" authorized
the scoped repair, needed collision-asset reads and guarded installation. Baseline
`e8c57490211ed3103fd98529a5aef03984470a8f`, initially clean master.
Follow-up estimate was1–2 hours. No required implementation or deployment work
remains in this checkpoint; further redesign requires a human-user follow-up.

| Field | Fixed scope and acceptance |
|---|---|
| Capability | Remove demonstrated full-floor visibility-scan cost from ordinary map routes, preserving exact floor/gate/event/crossing behavior; check Mushroom Rock and the other map collision assets for this common cost, then guarded-deploy the verified current build. |
| Milestones | All complete:397 EV/catalog audit;433 collision assets/327 nonempty floors; private exact visibility acceleration;20928 original/current visibility comparisons and654 exact short routes; sampled long Mushroom Rock and large-map improvements. Geometry/water/gates/reachability/audio/native actions and both173-hook reader profiles pass; warning-free release-flavor build, exact-payload scan and guarded deployment/read-back pass. |
| Boundary | Shared private route visibility implementation in nav_geometry.cpp and focused tests/tooling/docs; keep existing Mesh/public route interfaces, native hooks and producer ownership. Read only needed installed map collision/archive and deployment/preflight inputs. No installer/package/publication, game launch/control/probe, Tester Logs, settings/save changes or unrelated subsystem reopening. |
| Bounds | Shared enforced build/tool slots, 2GB aggregate ceiling per tree, one worker, below-normal priority, bounded CPU and finite audit workload. Evaluate combined repeated work against the cumulative25ms rule; throttled fixture timing is not gameplay responsiveness. |
| Necessary build dependency | Canonical SDL build refused the runner's GNU MAKEFLAGS=-j1 in NMake (U1065). Minimal local build_sdl3.bat adaptation clears GNU/CMake parallelism requests for inherently serial NMake only; kernel admission/memory/CPU controls remain enforced. Exit check: canonical native/launcher build succeeds under the same2GB runner. |
| Necessary reader-fixture dependency | Full reader run reached an obsolete hardcoded personal Summon save and stopped because it is absent; Via has the same dependency. Replace only those file reads with their already documented scalar regression states, retaining original EV/native replay matrices and every behavior assertion. No personal/tester save or Tester Logs read. Exit check: both complete173-hook reader profiles pass. |
| Evidence | [Current diagnosis/implementation/coverage](features/navigation/mushroom_rock_lag_20261101.md). Same20-run Sea/City long-case medians79–301ms→5–14ms; sampled Mushroom Rock cold routes54–390ms→5–22ms; Calm Lands1637ms→22ms. Exact outputs retained. All7 installed/staged/scanned hashes and unchanged INI verified;522 source/test hashes in the final receipt. Actual game impact remains unmeasured. |
| Done | Same-source original/current real-floor parity, known slow-case improvement, narrow gap/height/crossing/gate/cancellation regressions, all-map coverage/limits, required build/payload/security checks, closed game/launcher and seven deployed hashes. Actual frame/audible impact remains user-side. Preserve settings/saves/packages. |
| Recovery/closure | Closed at geometry SHA2563927dc16a121975df300aec9697407131b6947904873ad1ee17c9e6f58fd1b64 and deployed DLL952524c81b2c3960efea2424d64457d612162271cb97bcca266578388fa9057a. Exact inputs, baseline copy, successful budget/scan/deployment receipts and remaining limits: `Analysis/FFX/MushroomRockFix_20261101/verification.json`. Original numeric evidence preserved in baseline-verification.json. No rollback/commit/push/installer/publication. Other accepted designs and the recorded reachability-cache limitation remain separate. |

Previous October20 release checkpoint: the user resumed **0.5.9** with existing fixes to
unblock testers. Warning-free release build, guarded deployment, single EXE/ZIP,
actual installer/resource/transaction checks and prior-release/settings/save
preservation pass. [Release receipt](../install/release-0.5.9-20261020/release-verification.json).
Sea of Sorrow is gameplay-confirmed; later Sin remains tester-side. The user subsequently resumed all four documented minigame assists for0.6.
[Implementation/native evidence](features/puzzles/minigame_completion_20261020.md)
and expanded component/regression checks are complete; the warning-free
release-flavor build is guarded-deployed, all seven installed hashes match and
existing INI/packages are unchanged. [Current receipt](../install/minigame-verification-20261020/verification.json).
Gameplay confirmation remains pending; installer rebuilding/packaging is held.
No game launch/probe, publication or real registry work. Heartbeat PAUSED.

Earlier October20 checkpoints below retain their historical holds:

October20: the scoped [Free Search audio repair](features/puzzles/airship_audio_20261020.md),
offline checks and canonical release build are complete locally. **Deployment
HELD by the user's explicit instruction; no game files replaced.** Restore valid
airship audio while rejecting stale field/minigame loops. Installer/package
remains held. No unrelated confirmation/Y repair, game launch/control/probe,
Tester Logs, registry repair or publication. Heartbeat remains PAUSED.

October19 release0.5.8 complete: blanket airship mod-audio exclusion, confirmed
destination/password speech, Y/control/necessity documented only. Clean build,
guarded deployment, final EXE/ZIP and actual fixture installations verified;
[receipt](../../Analysis/FFX/RepositoryEvidence/historical-install/release-0.5.8-20261019/release-verification.json),
[implementation and deferred questions](features/puzzles/airship_password_20261019.md#release058-temporary-audio-exclusion).
INI and0.5.7 preserved. New suppression gameplay confirmation remains; no
loop-cause/Y investigation or publication. Heartbeat PAUSED.

# FFX/FFX-2 HD Remaster Accessibility Mod — Plan

Battle controller follow-up deployed: stick left all visible Overdrive; mod Y/Triangle active meter; stick down/Shift+H visible HP/MP panels. Both166-hook reader profiles and guarded569-hash build/installation checks pass; new gameplay confirmation remains.
[Current evidence and deployment](battle_panels_controls_20261016.md).

October16 new-feature delivery: Gagazet manual guidance/current-alignment cues and default-Off auto-success; rendered battle turn order/meters; contextual Grid/battle controller commands. Offline checks and guarded deployment complete; new gameplay confirmation pending. Kilika now user-confirmed. Installer held.
[Current delivery/evidence/limits](active_puzzles_battle_controls_20261016.md).

October16 follow-up complete: native Help line rows, prompt/selection/empty-slot
handling, Shift+I footer controls and native menu arrows; Kilika active-sequence
interaction guard; mandatory earned AP/gil/level gains; Customize sold-slot
visibility. Both reader profiles, original-code replay, delayed worker and
dev/release trial checks pass. Warning-free canonical build and guarded deployment
verified against559 source hashes/seven artifacts/PRISM/settings. User gameplay
checks remain; installer held. [Current evidence and checks](help_lines_kilika_20261016.md).

Latest October15 delivery: Tab > Help arrow buffers/Autodetail and retained I,
plus readable Zanarkand displays and27 matching floor glyph names, are implemented,
offline verified and guarded-deployed. Same-page worker ordering and nested native
signal reuse are covered.556 source hashes, seven installed artifacts, PRISM and
unchanged settings/package verified. Gameplay remains user-side; installer held.
[Latest evidence and priority checks](zanarkand_patterns_20261015.md).

October15 later follow-up complete: Help page dispatch/diagrams, real collision
gate decoding and preserved filter results, highlighted Quit choices, Kilika
owned Insert consent and separate Zanarkand first/return solver/manual guides
are implemented/offline verified and guarded-deployed. Both154-hook profiles,
original collision + authorized Besaid map, native choice replay and trial checks
pass; installed seven hashes/PRISM/settings verified. First Zanarkand visit opens
only the native gate; return handles treasure/stays. Gameplay confirmation remains
user-side, installer/ZIP unchanged and held. [Current evidence and priority checks](help_navigation_quit_20261015.md).

October15 current follow-up: report repairs and Sphere Grid F6 are implemented,
offline verified and guarded-deployed with seven hashes/PRISM/settings verified. Controller timing
and all unconfirmed gameplay remain user-side. The existing installer/ZIP is
unchanged and rebuilding remains held. This supersedes older Help-page deferral
for source work. [Current evidence and short gameplay checks](tester_report_20261015.md).

2026-10-14 current delivery complete: current-source deployment blockers and
Stone Gaze/shared debuff feedback repaired, offline verified and guarded-deployed.
Final Jecht auto-success, manual cues and taunt suppression are user-confirmed.
Opening guidance and default-Off assistance with saved preference preservation
passed the final canonical build and actual installed seven-file/PRISM checks.
The single0.5.6 installer/ZIP was rebuilt only afterward and verified; old
premature artifacts preserved and obsolete marker removed. New opening audibility
and other unconfirmed gameplay remain user-side. Reset monitor PAUSED; no
engineering/deployment/package blocker remains in this scope.
[Final delivery/evidence](title_prompt_and_settings_20261014.md#current-delivery-checkpoint).
The October12 night stop and documentation-only Stone Gaze restriction in the
[historical checkpoint](threading_audit_20261012.md#night-stop-and-required-resume-order)
were superseded by the user's explicit resume/fix instructions; no earlier
build was restored. Older dated tasks below retain their own scope/status.

2026-10-10 reported issues recorded for later work: Polish diacritics with the
already-held tester translation mod, preferring automatic detection plus a
persistent forced override in mod settings; actual displayed enemy defeat text,
including Overkill and rendered KO. If KO is not rendered as text, leave the
mod's current KO vocalization unchanged. Dylan also reports the Macalania Cloister
autosolver returns the player to the trial entrance instead of the room containing
the story event trigger. Correct destination and progression state remain unconfirmed.
Also check Airship menu option speech and the Overdrive mode select menu: options
read, but help does not. Confirm the rendered help text and ensure I reads it for
the current selection.
Implementation and validation pending;
[open issue requirements and acceptance](reported_issues_20261010.md).

2026-10-09 release 0.5.5 compiled/packaged: documented the latest open Grid
Status and post-jump swimming issues with the existing implementation.
V ignores Auto detail Off; only one of five Grid Status pages speaks details.
The southward approach after the Salvage Ship jump needs its own diving-state/
reachability marker, separate from the exits inside that passage. No feature
fix is included in this packaging pass. Clean tester build, five fresh native
checks, 558 installer assertions, repeated actual short/long payload installs
and five-file ZIP/checksum checks pass. [Known issues](exit_status_swimming_20261009.md)
and [release procedure/verification](release.md).

2026-10-09 combined maintenance: native shared-hook lock/error-state repairs,
Wakka modal highlight speech, long-path installer IO, six per-target stack-buff
animation cues and the all-map save-sphere audit. Built/offline-verified and guarded-deployed; final tester installer verified.
Gameplay acceptance remains user-side. Windows magic_0260 policy block and exact temporary
field-freeze cause remain unresolved. Evidence: [threading](threading_freezes_20261009.md),
[status timing](status_animation_timing_20261009.md), [installer](installer_long_paths_20261009.md),
[save spheres](save_sphere_audit_20261009.md).

2026-10-09 user requested Aurochs outcome selection: only Attack Reels applies
an immediate12-hit result. Element/Status/Aurochs pause for native choice lists;
all eight Aurochs matches pass in all ten actual modules. Build and delivery
status: [Aurochs choices](aurochs_choices_20261009.md).

2026-10-09 swimming control report: shared glyph lookup corrected against
native6E6860/631770 and original swimming/Examine EBP bytes. Menu/Cancel/
Confirm now follow configured physical controls, including remaps/alternates;
direction/shoulder/Start/Select tokens also verified. Both reader profiles pass.
Clean build/fresh proxy/swimming input checks and guarded13-artifact deployment
pass. Gameplay acceptance remains pending. [Evidence](swimming_controls_20261009.md).

2026-10-09 Wakka repeated detection failure: native scene selector79D310 and
own-session EB38 table identify omitted691-698 effect variants. All ten
actual layouts implemented/offline-verified; strict identity/ownership retained.
Element/Status/Aurochs keep choices, Attack uses12 hits; Aurochs Shot30FD is
one selectable result. Actual697 reproduces the old defect; all ten
modules and both reader profiles pass. Warning-free native build/fresh proxy and
guarded deployment/both compiled profiles/launcher/13 hashes pass; gameplay
acceptance pending. [Current evidence](wakka_detection_20261009.md).

2026-10-08 Sensor/overdrive/swimming follow-up: exact native Sensor HP plus
affinity/status/monster-description review; swimming HUD preserves Auto walk;
Tidus manual success-zone beep, Auron native combo success, Lulu count feedback.
Implemented, offline-verified, built and deployed with both profiles/launcher/
13 installed hashes checked. Gameplay remains pending. Wakka's subsequent
authorized extraction and current repairs are linked above. Separate Ghidra approval restriction removed.
See [current evidence and status](sensor_overdrive_swimming_20261008.md).

2026-10-08 later reports required further Inn/status/Help repairs: contextual
choice/service labels, finite crossings for winding routes, status announcements
at consumed effect playback, successful rendered numeric-zero/enemy-heal outcomes and resolved
aeon-name Help macros. User confirms Auto dodge; warning now plays at visual
flash start/tick0 on explicit request, Auto dodge remains6, with primary C/
controller help and one-press guidance. Implemented/offline-verified/deployed;
12 affected native summaries plus4 identity summaries, clean build/fresh proxy,
guarded closed-process deployment/both profiles/launcher/13 hashes. Exact live
Inn route, new speech and manual dodge acceptance pending. Own log only, no
game launch/probe/Tester Logs/ZIP changes. Sol alone.
[Latest follow-up and limits](inn_menu_battle_followup_20261008.md).

2026-10-08 current player-report repairs implemented, offline-verified and
deployed: distant inn routing, current map identity, live story-event eligibility,
per-encounter formation speech, Cheer/status mutations, Summon Help/vitals and
both lightning features.39 full native summaries plus10 final reader summaries;
clean build/proxy and guarded deployment/FFX+Will/launcher/13 hashes. Exact
Guadosalam live geometry, real lightning timing and these output changes await
the user's test. The visible battle bar is Overdrive; numeric MP is retained.
No game/probe/Tester Logs/ZIP access or changes.
[Current evidence and remaining limits](player_reports_20261008.md).

2026-10-08 butterfly/field/customization follow-up implemented, offline-verified
and deployed with all earlier maintenance. Both Makalania courses have native
starters, live targets, count/time, independent blue/red cues and hazard-aware
manual routes. Butterfly Auto walk is blocked because its octant steering cannot
prove narrow detours safe. Field spell/item targets announce displayed vitals;
Customize announces the updated native gear name. 39 full native summaries and
clean final affected checks/build/proxy; both compiled profiles/launcher and 13
installed hashes pass. Live course routes/performance/audio, target spell/item
behavior and actual customized naming await the user's test. No game launch,
runtime probe, Tester Logs access or ZIP refresh.
[Evidence, review fixes and model tracking](butterfly_catching_20261008.md);
[field RE](field_target_customization_20261008.md).

2026-10-08 console/lightning/HP follow-up implemented and deployed. Native utility
mutations use verified owner-bound jobs outside callback locks; stale console
focus/commands cancel. Thunder Plains warning defaults On, native auto-dodge Off;
general settings live under Miscellaneous with Speech on main. Battle HP reads
current plus percentage by default; Miscellaneous > Show maximum HP selects the
number.37 native summaries/focused checks, warning-free development build and
guarded deployment/both compiled profiles/launcher/13 hashes pass. Exact crash
reproduction, live dodge timing/streaks and physical remaps await user confirmation.
No game/probe/Tester Logs access or release ZIP refresh.
[Evidence and delegation tracking](console_thread_hardening_20261008.md).

2026-10-08 tester follow-up: all three explicitly authorized Dylan logs reviewed;
native log confirms repeated Djose/Moonflow route failures and saved-style battle
vitals. Tester Logs now has an explicit issue-scoped agent boundary/search guard.
Movement refresh retains discovery's useful callback mask; the earlier conservative
unreachable filter remains. Native Change renderer proves current HP/MP are drawn;
highlight speech now reads those values automatically, including with detail settings
Off. H retains its active-turn behavior. Sol's investigation/source review approved;
both reader profiles/all 34 native summaries, warning-free tester build, final
staged proxy and guarded deployment/both compiled profiles/launcher/13 hashes pass; actual
map/save and battle UI acceptance remains user-side. Existing0.5.1 ZIP unchanged.
[Evidence and delegation tracking](debug.md#restricted-tester-review-exit-refresh-and-change-vitals--2026-10-08).

Current exit-visibility repair is implemented, offline-verified and deployed:
34 native PASS summaries, warning-free tester build, final proxy checks and
guarded deployment/both compiled profiles/launcher/13 installed hashes pass.
Enabled current-map exits survive movement/uncertain route
construction; only actual native callback disablement or proved mutable-gate
removal hides them. Pinned endpoint floors, finite route-segment line crossings,
candidate retries and removed arbitrary coordinate/zone ceilings cover likely
causes. Sol's investigation/reviews were integrated by the primary; exact tester
map/save acceptance remains user-side tomorrow. Existing 0.5.1 tester ZIP retains
its previous payload; this maintenance repair is in the local installed/staged DLL.
[Evidence](debug.md#exits-disappearing-while-walking--2026-10-07).

Current0.5.1 installer migration/launch repair refresh is packaged and offline
verified:508 synthetic assertions, actual final EXE13 hashes/repeat fixture install,
stock validation/nonstock cleanup, true upgrade rollback and five-file ZIP/docs/sums.
Normal Install has no registry writes; optional FFX IFEO Debugger repair/restore
has explicit consent and verified backups. Previous release retained; native
payload unchanged. No actual registry edits/game launch/deploy. Private-mod
attribution and live UI/UAC/registry/gameplay acceptance remain user-side.
[Installer evidence and Sol handoffs](windows_installer_20261007.md);
[refreshed release](release.md#installer-migration-and-launch-repair-refresh--2026-10-07).

Current 2026-10-07 correction is implemented, offline-verified and deployed:
pedestal assistance uses the configured walk/push action (Space in the tested
setup), actual Besaid/Kilika contact movement and native inverse-mapped directions.
It announces current/required sides and actual key/button names; single native
Confirm animations remain distinct. Shared config-ID helpers now match native
keyboard/controller getters; startup dependency inventory covers 28 addresses.
The documented Windows installer is built with 13 embedded production files and
standard accessible controls;201 synthetic assertions and actual packaged-resource
installation pass. The 0.5-Test Build ZIP replaces distributed BAT/PS setup helpers
with the EXE and current docs/checksums. Previous local release retained. New
gameplay and interactive installer acceptance remain user-side; evidence and
delegation summaries: [current follow-up](player_followups_20261007.md#configured-push-action-and-side-guidance--2026-10-07)
and [installer](windows_installer_20261007.md).

The held-Confirm startup regression is repaired and deployed: new Installed
native addresses are individually verified and all26 pedestal dependencies are
checked before installation. Startup/validation/proxy exceptions are contained;
exact16-bit input access preserves adjacent memory. Full suite34 PASS summaries,
focused real-resolver/forwarding/canary checks, clean x86 build and both compiled
profiles/dependencies/launcher/13 hashes pass. User recovery confirmation pending:
[debug evidence](debug.md#vc-runtime-termination-after-pedestal-build--2026-10-07).

The earlier implementation gave all six trial pedestal mechanics direction/count
or distance guidance and held-Confirm assistance; the correction above supersedes
its consent binding. Original prerequisites,
movement scripts and autonomous animations remain authoritative. Integral sphere
recesses are separate destinations; Bevelle preserves staging and its 21-frame
probe/commit sequence. Astra investigated distinct rules; Sol investigated and
reviewed native input; primary integrated and verifies. Offline fixture coverage,
deployment status and unresolved RE/gameplay limits:
[current player follow-up](player_followups_20261007.md#held-confirm-pedestal-assistance--final-2026-10-07-follow-up).
Deployed after full/focused native checks, six label checks, a clean x86 build
and both profiles/launcher/13 hash verification. Gameplay acceptance remains pending.

Earlier contact-only repair:

Besaid pedestal retest still failed after the talk-priority repair. Native/script
tracing proves physical contact plus sustained movement is required. Besaid/Kilika
now share live-radius contact targets, aligned approach, actor-clear detours,
actual push activation and movement instructions; the Besaid guide checks its
inserted sphere prerequisite. Sol investigated/reviewed; primary integrated and
verified. Full suite/clean x86 build pass; deployed with both profiles, launcher
and 13 hashes verified. Gameplay acceptance pending. Other trial handlers retain
their distinct semantics; qualified limits/evidence: player_followups_20261007.md.

Repeated title crash, 2026-10-07: previous threading repair was insufficient.
The native adapter now preserves pending equal-stack tail-return records.
Dedicated pre-fix failure and repaired native return/unwind checks reproduce
and verify this defect. Full suite and clean x86 build pass; repair deployed with
both compiled profiles, launcher bootstrap and 13 hashes verified. Details in
debug.md. User confirms the title-transition fix works and the game loads again;
Besaid pedestal and final-facing retest is underway, with results pending.

Title-screen crash follow-up, 2026-10-07: central native callback serialization
and loading scopes are implemented and offline-verified. Windows records an
STL heap metadata failure; the precise container is unknown without a dump.
Concurrent reset/read access is a confirmed source defect. Full suite and
expanded two-thread regression pass. Clean x86 build deployed with both compiled
profiles, launcher bootstrap and all 13 hashes verified; details in debug.md.
Fresh title-screen loading needs user confirmation. No agent game launch.

Latest player follow-ups, 2026-10-07: all-six pedestal/recess routing, path
narration toggle/final facing, current-dialogue replay, tutorial speech/glyphs/
Status, Quit prompt, Rikku and swimming navigation/prompts/context are implemented.
Offline validation/build results are in debug.md. Deployed at the user's
explicit request after closed-process, compiled-profile and hash verification.
Earlier installed Primer labels and
Auto walk are gameplay-confirmed; new behaviors need separate confirmation.
Swimming console context/chord defects are fixed, but the reported softlock's
exact cause is unproven. See [player_followups_20261007.md](player_followups_20261007.md).

2026-10-07 player confirmation: pathfinding is working and much more accurate;
save spheres at Djose Temple and Highroad Agency are now findable on the
destination list. The reported location was Highroad Agency, correcting the
user's earlier "highland" description. Other saves/events remain unconfirmed.

Current follow-up: shared keyboard/controller input interruption releases
battle-opening protection on deliberate input, cancels superseded older output,
and schedules Tolk_Silence on the existing worker. New action/detail ordering
remains intact. Paths restore concise numbers/directions; Partial steps is a
saved, default-Off setting. Whole distances use a minimum of 1, as requested,
so short final movements never read "0 north". Exact geometry is retained. Validation/build status
is recorded in debug.md. Full native suite and both reader profiles pass; the
clean canonical x86 development build is installed, with both compiled profiles
and all 13 hashes verified. Latest speech/toggle gameplay acceptance is pending;
the user tests, and no agent game control is performed.

2026-10-07 controls follow-up: the user requires real-time Chocobo pickup sound,
without scanning. Existing movement/availability event producers already provide
this; added consecutive-movement regression coverage and clarified F1 is optional.
Development console moved from F12 to Shift+F1 in the field, preserving native
F1/minigame controls and NVDA's F12. Local development build enables the console;
release/test builds still exclude it. Djose Temple is `warp 82 0`; `warp djose`
targets the trial chamber. Final validation/install status is in debug.md.

2026-10-07 map/audio/FFX minigame maintenance is implemented and offline-verified:
397 map variants, complete authored callback traversal, 3,186 useful targets,
live membership/interaction/collision reconciliation, strict interaction-zone
paths and facing instructions, immediate beacon/walls, bounded asynchronous
speech/logging and boot-time replaceable audio. Blitzball Auto/command-mode
position keys/goals/turnovers and Catcher Chocobo continuous balloon cues/counters
use verified extracted bindings and native events. Full x86 suite passes both
supported profiles; Frida spatial model/syntax and native PCM fixtures pass.
The clean canonical x86 test build is installed; guarded deployment verified
all 13 artifact hashes, launcher bootstrap and both compiled native profiles.
Gameplay acceptance remains pending beyond the confirmed pathfinding and
Djose Temple/Highroad Agency save spheres: repeated saves/events elsewhere,
current-map audio toggles/facing, an Auto-mode match and balloon
collection at speed. The user runs launcher probes; no live probe/game launch
was performed. See debug.md, controls.md and side_content_plan.md.

Tester installation follow-up 2026-10-06: one BAT discovers Steam libraries, copies
all DLLs, registers launcher speech and backs up/removes known legacy Frida files.
Synthetic checks pass; release ZIP refreshed. User reports the tester got the
installation working. This confirms that tester's outcome, not every setup branch.
See debug.md for evidence and release.md for packaging.

Next installation improvement, requested 2026-10-06: replace the BAT/console
workflow with a Windows installer using standard, screen-reader-accessible
Windows controls. Let users browse to their Steam directory or Steam library
folder using a normal folder dialog, show the resolved game folder, and provide
labelled Browse, Install and Cancel buttons plus accessible status/errors.
Support keyboard navigation; do not require pasted paths or unexplained numeric
installation choices. Collapse equivalent Windows paths case-insensitively.
Retain full DLL installation, launcher configuration preservation, player settings,
legacy Frida backup/cleanup, checksum verification and failure rollback.
Status: implemented and packaged 2026-10-07; see the current entry above and
[installer verification](windows_installer_20261007.md). Live UI acceptance pending.

0.5-Test Build prepared 2026-10-06: native test flavor compiled and packaged,
installation/key docs updated, 13 payload hashes/x86 checks and launcher XML
fixture/7-Zip integrity passed. Known Kilika recess issue retained. No remote
publication. Procedure: release.md.

2026-10-06 live follow-ups: player confirms KO, Sphere Grid and Besaid solver.
Formation is bounded to eight enemies and starts at native appearance; opening
banners queue behind protected speech. Native pad edge dispatch consumes reserved
controls on both backends; descriptions require a real menu. Prepared voice
holds early captions until playback policy resolves. Mutable native collision
states refresh trial-door routing; inactive trial object targets retain labels.
All 95 guide actions use matching catalog names; Kilika has 16 corrected actions.
F9/F10 select previous/next, F11 reads selection, Shift-F11 reads independently
inferred state or reports unavailable exact state. Full native suite/prototypes
pass; warning-free x86 build and guarded deploy verified both compiled profiles
and 13 installed hashes. Live acceptance pending. Evidence: current debug.md entry.

2026-10-06 testing corrections installed: brief original controller startup; F4/F5
from character, Backslash/Shift+Backslash from cursor with the same selected
planner; confirmed native Miss/KO and visible enemy-formation announcements.
Actual VBF model extraction/visual review separates objects from NPCs; books
are Objects/Book, unknown actors Object. 907 NPC targets require character
model evidence. Canonical build and native checks pass; live acceptance pending.
See debug.md and navigation_asset_audit_20261006.md for evidence/deploy status.

2026-10-06 NPC follow-up installed: concise authored names, repeated actor-local speakers,
services, sprite families and event functions replace generated Talk/Shop phrases.
Belgemine's reward script remains an NPC. All 397 source variants and 2,442 labels
are audited; existing native UI events own actual dialogue/prompt speech. Field
callbacks skip battle/scene navigation work. Banner, original-span and reader
callback timings remain available. The player attributed slow animations to
low RAM/concurrent workloads, not the mod; that investigation is closed.
Native verification/deploy and pending live acceptance: current debug.md entry.

## Accessibility alignment pass — 2026-10-04

Earlier 2026-10-06 controls/battle pass (origins superseded above): cursor-based forward/backward
planner guidance, persistent F2 path selection and Shift+F2 reset; requested
field/menu/battle controller defaults; G gil, M map, U saved unreachable filter;
H active character/aeon HP/MP/status; numeric KO graphics excluded from healing;
AP/Sphere Levels and gil/rewards follow separate native phases. Shops read
visible comparison HP/MP, abilities and empty slots without computed deltas.
Full native suite, final targeted two-profile checks, warning-free canonical x86
build and pre/post deployment checks/all 13 hashes pass. The player attributed action
slowdowns to low RAM/concurrent workloads; the mod investigation is closed.
Tolk is prompt and blocked-Tolk callback independence passes, with
slow-reader timings added. Live acceptance remains. Evidence: debug.md's
2026-10-06 entry and install/controls-*-20261006*.log.

2026-10-05 beacon toggle/arrival repair installed: F6 and settings close refresh
route audio immediately; arrival sound requires Beacon and Arrival, cancels on
disable and cannot replay later. Spoken arrival stays independent. Full native
suite, x86 build and 13 installed hashes pass; live audio acceptance remains.
Evidence and scope: debug.md's beacon repair entry.

2026-10-05 small direction follow-up installed: native selection scoring
distinguishes simultaneous diagonals from alternative single arrows throughout
grid guidance. Exact Flee/Defense regressions, both-profile readers, canonical
x86 build and deployed artifact verification pass; live acceptance remains.

2026-10-05 orientation/interaction follow-up installed: contextual F2/F3/F4/
F5/O/S; Overdrive auto-success in F8; Standard character-section guidance and
nearest-entry selection; Expert stat focus and generic branches; O section and
nearest forward/backward junctions. F3 validates cumulative owned keys and
rounded movement levels from the actual pawn. Inferred innkeepers are Shops;
navigation filters active native channels/current entries and aims at reachable
interaction zones/crossing exits. Gear details use visible panel names/slots.
397-script/646-exit audit retained; arbitrary live story predicates/transitions
and gameplay acceptance remain open. Canonical x86 build/full native suite,
both compiled executable checks and 13 installed artifact hashes pass. Evidence
and installed hashes are in debug.md.

2026-10-05 interaction/log follow-up installed: native choice
anchors fix book/shop first and last rows; complete current-page text and native
substitutions replace first-line-only decoding. Native page advances speak without
reading future pages. Current game/launcher logs stay beside DLLs; logs retains
twenty earlier reader sessions in total with oldest removal. Movement is now
user-confirmed working; new "Preparing to move" starts at the native preview event
before its delayed confirmation. Canonical native x86 build, full native suite, both compiled executable checks
and all 13 installed artifact hashes pass; fresh gameplay acceptance remains.
Primary evidence and regression scope: debug.md's current interaction entry.


2026-10-05 movement follow-up installed: native "Move to this location?" prompt,
initial/moved Yes/No and reopening speech; I reads the actual confirmation.
After Yes, explicit character/destination-node feedback and changed Sphere Levels
use committed native state, with no move claim for No/cancel. Archived exact
callback signature, both reader profiles, native x86 build and compiled deployed
checks/13 artifact hashes pass. User confirms movement works; debug.md
records screenshot, source bodies, current own log and validation.

2026-10-05 Sphere Grid follow-up installed: corrected inverted native disabled
byte (false Unavailable at both 99 and 98 Power Spheres); unactivated nodes now
announce the required native sphere, including lock keys. Native x86 build,
two-profile reader regressions, planner suite and compiled deployment checks/
13 artifact hashes pass. Fresh-start speech acceptance remains open; debug.md
records the user log, archive evidence and exact validation.

2026-10-05 current follow-ups: naming glyph/control speech plus contextual F11;
field-item initial/all-party HP-or-MP targets; equipment slots; visible-page Status
arrow buffer; grid exit prompt and concise planner summaries/next steps. Native
source and the complete fixture set pass; canonical deployment and both compiled
executable checks/13 installed hashes pass. Controller refresh now covers the
save/load framework input path. Tolk and disk output no longer hold game callbacks;
new event timings will help verify the remaining load-time report. Current build,
full-suite/deployment status and primary evidence: debug.md's current entry.

2026-10-05 movie-caption follow-up: ordinary movie TK dialogue receives native
movie-audio suppression. The post-game audio drama's separate timed captions
have a deployed native reader and an independent Will caption-only profile. Both use
the output mode saved through FFX's F8 menu; silent/paused/muted/failed audio
remains readable. Compiled deployment validation covers both executables.
Source evidence corrects the old unconfirmed FMV claim; live caption/speech/
braille acceptance remains under user control. Details: debug.md.

2026-10-05 voiced-dialogue setting implemented and deployed: F8 cycles Suppress (default),
Braille only and Speak anyway, saved immediately; F11 explicitly speaks the
latest line. Native voice events control NPC/event dialogue policy while choices,
Help and menus retain normal output. Full native and import-thunk ABI fixtures
and canonical deploy pre/post profile checks/13 artifact hashes pass; live acceptance is pending.
Native voice scope/evidence and embedded-video limitation: debug.md.

2026-10-05 follow-up: user confirms Sphere Grid speech works. Planner/menu
keyboard leakage is repaired and installed: native keyboard-update registration
recovers missed factory observation, all message phases and DirectInput Peek
are consumed, and held keys drain through close. F3 now opens abilities for the
native active character directly, with independent saved destinations. Canonical
x86 build/full native suite and installed compiled checks/13 artifact hashes
pass; new live input/contextual acceptance remains. See debug.md's current entry.

2026-10-05 game-speech regression repaired and installed: the proxy/Tolk loaded,
but the reference-only FFEscMenu signature refused the supported installed
layout and aborted every game reader. Launcher speech was already working.
Exact profile-specific signatures now pass the compiled reader resolver against
the installed executable. Deployment requires this check before copying and
after installing, closed processes, all x86 dependencies, launcher bootstrap
and 13 artifact hashes. Separately, launcher native settings have no addon
speech/control overrides; custom image menus retain their events and resume
on activation after dialogs close. Full native, launcher and deploy refusal
fixtures pass. Fresh-start spoken acceptance is pending; see debug.md's
2026-10-05 entry for cause and evidence.

Implemented the spoken FF12-style F8 settings menu, persistent settings and
controller rebinding, x86 SDL3 controller ownership/native control forwarding,
embedded Bravely beacon/arrival sounds and collision wall tones. Shared speech
and native description/equipment helpers centralize their producers. ESC focus/
binding values, status changes, silent actions, AP/key-item/gear rewards, grid
definitions/activation and failed navigation have source repairs and fixtures.
Full change/evidence/next-session list: [accessibility_upgrade_20261004.md](accessibility_upgrade_20261004.md).
Deferred activity integration: [side_content_plan.md](side_content_plan.md).

2026-10-05 shortcuts: F8 settings, I descriptions (N compatibility alias),
F6 beacon, F7 Autodetail. Updated trial shortcuts: F9/F10 previous/next,
F11 selected step, Shift-F11 inferred expected step; repeat outside trials. Autodetail is also a saved settings row. The 2026-10-05 description
pass centralizes gear narration and adds the remaining native description owners;
I and Autodetail still need live acceptance on each menu. F3 opens the active
character's ability Sphere Grid planner; backslash reads its path, Shift-backslash the next
connection, and O reads orientation. Source/fixture evidence is in the handoff.

Gameplay acceptance remains open. This pass addresses FFX; FFX-2 and Last Mission
still need independent profiles/readers. Live grid/description acceptance,
full enemy Scan/CTB review, Wakka/Rikku assistance, final dynamic battle
text formatting and phased result announcements remain concrete follow-ups.
No game launch, focus change or live diagnostic was performed in this session.
Both canonical builds and combined offline checks pass. The default development
build and x86 SDL3 are installed; five DLL SHA-256 checks passed. Deployment
evidence and hashes are in the alignment document linked above.

## Current Cloister follow-up — updated 2026-10-06

User requests the actual context-sensitive puzzle option as well as the console.
F8 now opens global accessibility settings; its Cloister row detects all six
trials and toggles solving on the next physical interaction;
Destruction Sphere interactions reveal/collect and stay, other interactions
collect before requesting original completion/exit scripts. F9/F10 select guide
steps; F11 reads selection and Shift-F11 reads inferred state. Menu controls
expose 95 guide actions and native collision paths, with Bevelle
native junction events and Zanarkand pattern branches. This is an explicit
completion shortcut, not a replay of all manual placements/animations. Exact
manual routes and other solvers still require gameplay validation; the player
confirmed Besaid autosolving on 2026-10-06.

F12 console is local-development only; --release and --test-build exclude it
while retaining the player menu/guide. Canonical native builds and combined
offline fixtures pass. Installation and exact evidence: Docs/cloisters.md.
Do not launch/focus/warp without fresh user permission. No live test was run
for this follow-up; testing remains under the user/testers' control.

## Overview
Screen reader accessibility mod for Final Fantasy X, X-2, and X-2 Last Mission (HD Remaster)
using Tolk for speech/braille output. Targets all menus, battle systems, navigation, and
minigames across all three games plus the launcher.

## Features

### Core Infrastructure
- [x] Game architecture discovery (Ghidra + Frida RE)
- [x] DLL injection mechanism (proxy DLL — d3d9 or dinput)
- [x] Hook framework for custom engine
- [x] Tolk integration and speech output
- [x] Configuration system (FFXAccessibility.ini; spoken F8 settings and controller assignments)
- [x] Logging system (mod log file)

### Launcher
- [ ] FFX&X-2_LAUNCHER.exe game selection UI vocalization (*C++/CLI event adapter + native Tolk worker built; original actions, English hotspot order/sounds, native dialog isolation, custom speech restoration and CLR bootstrap pass an offline surrogate; user confirms launcher speech works, latest native-settings handoff needs live acceptance*)

### Native C++ rewrite
- [x] Audit local native references, current loader and transition ownership risks
- [x] Document x86 bootstrap, event-owned memory and copied speech queue design
- [x] Build x86 main-menu vertical slice, native speech bridge and transition instrumentation
- [ ] Verify teardown/actor-create events and original failure in the user's test flow
- [x] Port existing readers with one native speech producer per feature (*Session 72; combined gameplay validation pending*)
- [x] Remove Gadget from production startup (*user requested full migration before live tests; transition stress testing remains pending*)

### Menu Vocalization
- [x] Main menu
- [ ] Items menu (*native C++ input/list repair deployed: ordered slots, both columns, counts, separate Key Items and return from Use; offline event fixtures pass, gameplay validation pending*)
- [ ] Equipment menu (*native ordered gear names and ability details deployed; gameplay validation pending*)
- [ ] Abilities menu (*native ordered field-list reader deployed; gameplay validation pending*)
- [ ] Status screen (*native comma/period review includes gear names; remaining detail panels and live validation incomplete*)
- [x] Config/settings menu
- [ ] Save/load screens (*native slot/popup readers installed; end-to-end validation incomplete*)
- [ ] Shop menus (*native buy/sell names, prices, quantities and confirmations implemented; live validation pending*)
- [ ] Field Overdrive, Aeons, Formation and Customize (*native bars/lists, both Formation stages, Aeon selection/attributes/Increase and material requirements deployed; comparison/detail panels and live checks remain*)
- [ ] Help (*native input-armed decoded-text reader deployed; idle-silence fixtures pass; actual Help pages and controls remain unvalidated*)
- [ ] ESC/system pages (*native focused audio/video labels and values, keyboard/controller catalogs and binding changes implemented; live row/value acceptance pending*)
- [ ] All other submenus (*source coverage table: gameArchitecture.md, 2026-10-03 audit*)

### Sphere Grid (FFX)
- [x] Grid navigation and cursor tracking (*character name on open/switch; selected node*)
- [x] S hotkey — all-characters S.Lv available readout (*session 40, 0.1.1*)
- [ ] Node information vocalization (type, stat, cost) (*native full descriptions/ability lookup, stable node IDs and route movement costs implemented; live acceptance pending*)
- [ ] Path/connection awareness (adjacent nodes) (*F2 Standard section/Expert stat selection; F4/F5 branch/end guidance; O section/nearest branches; F3 key/level validation from pawn implemented; live acceptance pending*)
- [ ] Action menu / sphere inventory (*native C++ slot/callback readers deployed; full-index scrolling and nested ownership fixtures pass; live validation pending*)
- [ ] Activation/level up feedback (*native character-specific activation and actual before/after stat values implemented; gameplay acceptance remains*)

### Battle System — FFX (CTB)
- [x] Turn order / CTB bar readout (*T hotkey — whose turn, session 15e*)
- [x] Command menu navigation (Attack, Magic, Items, etc.)
- [x] Target selection
- [ ] Enemy information (name, HP, weaknesses) (*name + HP % reads during targeting; weaknesses not implemented*)
- [x] Damage/healing announcements
- [x] Status effect announcements
- [ ] Summon/Aeon menus (*window type mapped but not end-to-end tested*)
- [ ] Overdrive menus and execution
- [ ] Party swap (*window type mapped but not end-to-end tested*)

### Battle System — FFX-2 (ATB)
- [ ] ATB gauge status
- [ ] Command menu navigation
- [ ] Target selection
- [ ] Dressphere switching
- [ ] Special dressphere abilities
- [ ] Chain attacks

### Pathfinding
- [x] Entity detection per map (NPCs, exits, items, save points)
- [x] Navigation to entities (directional guidance) (*A* over the game's navmesh; backslash hotkey*)
- [ ] Map awareness / current location
- [ ] Orientation feedback
- [ ] Exit destination validation (*2026-10-03 source fix: worker-local jump tables/JSR, literal ownership, room-to-area mapping, stable worker identity; offline regression passed; live transitions pending*)
- [x] Extract offline FFX map scripts and map/worker/dialogue evidence
- [x] Contextual NPC/event labels (*concise source-local speaker/service and sprite inference implemented; live identity acceptance and actual icon display binding remain pending*)

### Blitzball (FFX)
- [ ] Custom accessibility play system (design TBD)
- [ ] Player/ball position awareness
- [ ] Action selection
- [ ] Score/time tracking

### Chocobo Minigame
- [ ] Custom accessibility play system (design TBD)
- [ ] Obstacle/balloon awareness
- [ ] Timer/score feedback

### FFX-2 Specific
- [ ] Dressphere / Garment Grid navigation
- [ ] Mission select / chapter navigation
- [ ] Percentage completion tracking

### Last Mission (FFX-2_LM.exe)
- [ ] Dungeon navigation
- [ ] Turn-based combat in Last Mission
- [ ] Dressphere management
- [ ] Floor/progress tracking

### Cloisters of Trials — added 2026-10-03
- [x] Locate extracted scripts for all six trials, native puzzle prompts and variable tables
- [x] Save timestamped inventory with code, workers, entries/jumps, floats, raw variable bindings and native English strings
- [x] Compile all six worker-local control-flow models with guards, writes and REQ/JSR dependencies
- [x] Define normal/treasure dependency phases and reset/revisit policies for all six; retain completion/chest/flag witnesses
- [x] Author/register one shared native-getter, event-driven Frida state-validation prototype
- [x] Run combined offline checks: 11 Python checks, both six-trial native profiles, unsupported/mixed-profile refusal and JS syntax
- [x] Directly run authorized all-six game/RE binding and interaction pilots; verify current getter ABI and selected declarations
- [ ] Verify staged installed native address profile live; all 174 addresses resolved, both offline reader profiles pass, prior startup batch failed at four hook sites
- [ ] Validate current-action availability, facing/spatial binding, charge, bridge/rail/tile semantics and reset/revisit behavior
- [ ] Implement and deploy all six validated directional solutions and native spoken guidance as requested

Session 74 implementation and live evidence: [cloisters.md](cloisters.md).
The requested six playable solutions remain unfinished. All-six pilots are
binding/interaction evidence, not six solved routes. Saves/proxy were restored.

## Next task handoff — 2026-10-03

### Current implementation checkpoint — Session 72

Latest migration instruction: **migrate all existing functionality, then test**.
This supersedes Session 71's intermediate live transition gate.

All existing FFX reader and hotkey implementations are now ported to native
C++ in src/native: field menus, dialogue/title/popups, save/load, config/status,
Sphere Grid, battle/effects/rewards/Overdrive assists, navigation/exits/ATEL/A*
and input. Production starts directly through the x86 dinput8 proxy and never
loads Gadget or a JavaScript bundle. One copied-string Tolk_Output worker owns
game speech/braille. The original launcher retains its C++/CLI event adapter
and separate native speech worker. FFX-2 and Last Mission still have no verified
reader implementation; the proxy refuses FFX RVA hooks in those executables.

Items repair is included: native ordered item slots, both columns, quantities,
separate Key Item ordering and announcements on return from Use. Silent field
menus include bars, Equip/Abilities/Overdrive, Formation, Aeon selection/
attributes/Learn/Increase, Customize gear/recipes, material requirements and
equipment abilities. Shops read native buy/sell order, names, prices, owned
counts and item quantity totals. Generic confirmations use native prompt/choice
pointers; Help and Sphere Grid action/inventory readers are ported too.
ESC help remains native and Audio value changes now use native labels.

This completes migration of the existing reader implementations, **not every
accessibility feature in this plan**. ESC focused labels, video/key-binding
values, some comparison/detail panels and Sphere Grid node stat/cost/activation
feedback remain incomplete. No invented narration or guessed Flash focus
mapping was added. New coverage passes archive-derived offline fixtures; live
Items/menu/transition behavior is not yet user-confirmed.

Canonical build: src/proxy/build_dinput8.bat builds the native game and launcher
DLLs and deploys them with dependencies, backups and mandatory SHA256 checks.
--no-deploy stages. src/build/build.bat forwards production builds to that entry;
--prototype builds the retained Frida reference offline and never deploys JS.
Full prototype entry suppresses all producers if native ownership mask 7F is
present. Legacy Gadget/bundle files may remain solely for original-proxy rollback.

Offline validation passes: x86 ABI adapter (11,000 calls, cdecl/stdcall/fastcall/
thiscall, recursion, x87/SSE); production native menu/battle/save/config/status
fixtures (65 hook sites, including navigation); native ATEL/navmesh/A* fixtures; DirectInput state/
buffered input, Shift/repeats/focus/generation/fallback; copied speech/guarded
decoding; DirectInput forwarding/no Gadget; original-launcher CLR/action/settings
and installer fixtures; JS menu/charset fixtures; 13 prior ATEL regressions.
Logs are install/native_tests_all.log, native_build_all.log,
launcher_tests_all.log, menu_events_all.log, charset_all.log and atel_all.log.

Canonical deployment status and hashes are recorded in Session 72's journal.
Fresh-launch combined user checkpoint: launcher arrows/Tab/Enter and settings;
main/Items columns/Key Items/return from Use; field menus, shops and confirmations;
Help and Sphere Grid menus; battle commands/targets/HP/status/rewards/hotkeys;
navigation scan/cycle/category/distance/path; repeated map transitions, save load
and battle return. Read FFX_SR_Native.log and FFX_Launcher_SR.log if anything
fails; FFX_SR_Latest.log is legacy and no longer updated by production.

Actor allocation/explicit-position/disposal hooks replace passive frame scans.
Resource-loader return still does not establish completed actor/worker population.
That event timing and the original transition failure need the combined live
checkpoint. No game/Frida/Ghidra execution occurred during Session 72.
Session 74 below records the later authorized game/Frida tests and native
startup failure; the previous user-run-only handoff is superseded for Cloisters.
Timestamped archive extracts and native_list_events diagnostics remain local.

src/proxy/restore_before_native.bat restores the backed-up original proxy and
launcher configuration. Existing legacy files are retained for that rollback;
the offline rebuilt prototype bundle is not silently installed. Restart both
processes after deployment or rollback.

### Earlier approved order and puzzle handoff

The rewrite order in this historical section is superseded by Session 72's
completed migration and the user's instruction to do the combined live test next.

Start with AGENTS.md and CODEX_MEMORY.md. Detailed evidence is in
gameArchitecture.md's **Source audit — 2026-10-03**; debug.md records the reopened
exit failures; session51_current.md Session 70 records changes/tests/deployment.
The current working tree is intentionally uncommitted; preserve its source and
pre-existing deploy/journal changes. Do not mistake investigations/proposals for
shipped C++/launcher/NPC features.

User-approved project order (C++ rewrite first):
1. Begin the native C++ rewrite with an x86 vertical slice around a validated
   reader (for example the main menu) and map-generation/owner-thread
   instrumentation. Prove repeated map transitions, loads and battle returns
   before migrating remaining producers.
2. User validates the deployed exit fix during real map transitions; capture the
   current mod's own log if it fails. The build/deployed bundle already matches.
   This validation does not block starting the C++ rewrite.
3. Repair Items using its actual input/list sources, then cover the silent native
   submenus. Preserve native text and ordering; do not port the broken universal
   TkWindow assumptions or existing polling as new architecture.
4. Validate NPC worker-to-actor identity and contextual labels; prototype the
   original launcher's accessible hotspots/settings using its original actions.

### Current puzzle checkpoint - Session 74

User clarified that all six solutions must be playable in the game, cannot
visit every Cloister themselves, and explicitly authorized Codex to operate
FFX and the RE tools. Continue all six as one implementation task; the earlier
user-run launcher handoff is superseded. Do not ask the user to supply trial access.

The six static designs, 601 entry models and 6,598 request/subroutine links
remain available. Live native bindings and interaction pilots were exercised
in all six room/script pairs. Eleven Python checks, both profile fixtures,
unsupported/mixed-profile refusal and JS syntax pass. The current-build ABI
and selected getter fields are validated; production guidance is not implemented.

Existing native reader startup fails the entire hook batch: unsupported
functions at 4CCEA0, 4D77C0, 4A2100 and 426770. The installed executable
differs from the reference native addresses. All affected hook/getter/global
addresses need validation; fixing only reported failures or adding a blanket
RVA offset is unsafe. Game capture remained blank even in a stock comparison,
although native scripts ran. Restore the reader runtime prerequisite, then
validate availability/facing, charge, bridge restoration, rail direction events,
complete tile patterns and reset/revisit behavior before enabling six guides.

Direct RE requests bypass availability and the shared treasure bit does not
prove six chests. No first-visit story seed was executed. The test hosts/game
are closed, the original proxy restored and all five save hashes verified;
one changed autosave was restored. No native production change was deployed.
Source, exact profiles, limits and timestamped outputs: [cloisters.md](cloisters.md).

Docs/Scripts, extracted evidence and install artifacts remain local and
Git-ignored. A fresh clone needs that evidence copied or regenerated.


### Current task correction — 2026-10-04 native utilities

User directs offline implementation instead of extended live route testing:
all six Destruction Sphere/treasure and completion commands, an accessible
warp console, and script-based navigation cleanup. Do not warp the user or
launch/take focus unless they explicitly request it. Remaining gameplay
checks may be distributed over time to testers. This supersedes Session 74's
requirement to prove full manual routes before implementing utilities.

Native source and staged catalogs are complete: F12 console; help/where/warps;
validated room/entrance warps; separate trial treasure, collect, status, finish;
explicit recovery warp. Original bytecode handles reveals and chest grants.
Navigation omits ambient-only workers and binds inferred labels to live
worker/actors. All-six fixtures and both existing reader profiles pass; new
console/continuation/navigation behavior is not live-validated. The final DLL was installed after verifying the game and launcher were closed;
all installed hashes match. Next launch/testing remains under user control.
Current instructions, exact evidence and limits: Docs/cloisters.md.

The earlier exact-profile and original-launcher repairs are deployed; native
features 127/speech-ready 1 and accepted Tolk title/load/field output were
observed. User confirmed launcher sounds, threading and exits. The new utility
build uses feature bit 80 (combined mask FF); that DLL is installed but has not been launched for gameplay validation.

2026-10-05 description/grid deployment: canonical native build plus full suite and final planner/two-profile reader fixtures pass; installed with five DLL hashes verified while game/launcher were closed. Live acceptance remains open. Current controls, coverage, evidence and hashes: Docs/accessibility_upgrade_20261004.md.


## October14 menu/results scope completed; installer held

All current reports implemented, offline verified and guarded-deployed. Next: user checks the new title cue, native Help, status/empty pages, sparse lists, contextual Escape I/F7 and results before/after Confirm. Armor and Mode Select/help already confirmed. Recompile/package the single installer only after the user ends its current gameplay hold. [Evidence and concise procedure](menu_followups_20261014.md).


## October14 user-confirmed Help menu restoration; pages deferred; installer complete

Help menu speech is gameplay-confirmed; information pages still do not assemble into buffers. Recorded as an open known issue; user explicitly deferred further repair and requested installer compilation. No code changes. Single0.5.6 installer/ZIP now rebuilt and verified against deployed b5ca payload;805 source and130 actual dependency assertions, final EXE short/long install/reinstall and26 resources/five ZIP files/docs/checksums pass. Prior package retained; marker removed only after validation; settings unchanged. See [current release/evidence](release.md). Prior held and Help page-complete claims are superseded. Monitor PAUSED; no game/native DLL/backend/registry execution or publication.


## October16 renewed Kilika blocker before Gagazet support

The user retested the deployed idle-dispatch repair and reports continued stall.
Disabled destruction-recess prerequisite is now identified from original room
setup and repaired with a scoped native activation. Expanded original-code
dev/release replay passes; final canonical build/deployment is tracked in
[the current repair record](help_lines_kilika_20261016.md#latest-user-report-the-deployed-idle-dispatch-repair-still-stalls).
User gameplay confirmation is pending. Gagazet guidance/timing plus a separate
default-Off automatic solve option remains authorized after this blocker; both
puzzles are in310/mtgz0700. Installer remains held; reset monitor PAUSED.
