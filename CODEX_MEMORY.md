# FFX current memory — December17

[FFX-2 mission speech and Last Mission](Docs/features/runtime/index.md#opt-in-ffx-2-mission-speech)
are staged locally on pr/ffx2-extras. Mission Select, Floating Ruins and
supported mission HUDs use owned snapshots and existing speech and input owners.
Last Mission adds dungeon panels, floor and combat feedback, and island and
dungeon navigation. The Last Mission review fixes preserve core hooks when a
popup or wall hook is refused, let repeated dialogue speak after a fresh
message reset, and put defeat wording on EXP awards. Native input and floor
events own visit retirement. Type-7 traps stay excluded. Gameplay and Last
Mission Save/Load speech remain open.

[FFX-2 main-story field navigation](Docs/features/runtime/index.md#opt-in-ffx-2-field-navigation)
uses the opt-in X-2 reader, shared navigation keys and owned field snapshots.
The chapter and Floating Ruins archive checks pass offline. The Filter
shortcut confirms its state when control withdrawal interrupts reachability.
A refused navigation hook withdraws the whole group. Celsius elevator order
outside the Bridge and gameplay confirmation are pending. Field navigation
includes qualified resident labels, the Cloister lift return cue, the Kilika
checkpoint guard count and the higher X-2 actor bound. The runtime guide lists
the remaining room-specific gameplay checks.

The FFX-2 review fixes keep opening prompts across choice focus changes
and retire superseded numeric speech before delivery. Closing results retires
explicit I review and leaves the automatic summary queued. Failed hook groups
keep earlier registrations and refuse batch enable if neither removal nor
queued disable succeeds. See the [reader behavior and gameplay checks](Docs/features/runtime/index.md#opt-in-ffx-2-main-story-battle-speech).

[Current hand-merges and FFX-2 development](Docs/plan.md#prs-49-through-73-and-ffx-2-development)
records the integrated FFX fixes and owner-approved Bevelle ride assistance
from #66. FFX settings open from the title, interactive field and supported
menus. #72 is closed. #75 adopts the mouse-only startup fix, with offline
startup checks passed and #69 desktop confirmation pending. FFX-2 main story
and Last Mission are full public release targets. The
separately staged #68 foundation supplies startup and mode identity for
mode-specific readers. [The #74 hand-merge](Docs/plan.md#december28-ffx-2-title-and-menu-hand-merge)
adds opt-in title and main-story menu speech with context-owned F11 repeat.
Local gameplay confirmation is pending.

The [keyboard follow-up to #75](Docs/features/runtime/index.md#startup-without-a-raw-keyboard)
uses the game's own window events when the local raw keyboard is absent.
It preserves short taps for PInput and clears them on focus loss and loads.
Real FFX and FFX-2 software-keyboard confirmation is pending.

[Field camera cues](Docs/features/navigation/index.md) use the cut's own
speech request outside a route. Movement can cancel an earlier observation
without silencing a subsequent camera change.
[Interaction walks](Docs/features/navigation/index.md#movement) count progress
per waypoint. A blocked talk route can be rebuilt once against the same owned
target. Arrival speech waits for native facing. Macalania sphere walks use the
scripted socket face and the live pedestal clearance. Control loss speaks its
reason. The guide projects socket faces through the camera and announces
bridge restoration from the observed flag change. A held push walks back
to the Macalania stand after an outward coast. The correction can reuse
the spoken arrival and hand control to the push without a cancellation.

[Auto walk](Docs/features/navigation/index.md#movement) starts from the approved
leg and withholds steering during overlapping updates. Macalania distinguishes
push input from native motion. Early release cancels assistance with retry
instructions. Release after launch preserves completion speech.

[Besaid destination filtering](Docs/plan.md#december17-besaid-destination-filter)
uses native progression gates only with Hide unreachable destinations enabled.
Retained scene, list and collision checks passed. The
[1.0.4 payload refresh](Docs/release.md#release-104-refresh--december-17-2026)
is published. The game is uninstalled and gameplay confirmation remains pending.

[PRs #34 through #47 and 1.0.4](Docs/plan.md#december15-hand-merges-and-version-104)
record the hand-merges, including the partial #43 and #45 adoptions. PR #44
passed exact-route and timing comparisons on two retained large floors.
[Release 1.0.4](Docs/release.md#release-104--december-16-2026) is published
as GitHub Latest. The ZIP passed exact-package scans, synthetic installs and
public download verification. The game is uninstalled and the integrated
build awaits gameplay confirmation.

[Pull request review hold](Docs/plan.md#november24-pull-request-review-hold).
Review each PR with the user, record the decision, and close it when work on
it is complete. The game is uninstalled and deployment is on hold for this
review session. The approved
[clean-checkout build and Windows CI](Docs/release.md#developer-build-and-ci)
is integrated. PR #3 closed after successful CI. The review hold still applies
outside specific approvals.
The approved [PR #4 hand-merge](Docs/plan.md#november24-pull-request-review-hold)
uses native Items opening and cancellation events. Blank cells, popup focus
and optional field indexing pass offline. PRs #1 through #4 are closed.
[PR #5](Docs/plan.md#november24-pull-request-review-hold) is integrated across
settings, Windows messages, Japanese punctuation, keyboard release ownership,
stale controller frames, hooks, reset retry and guarded reads. Reset retry is
event-driven and page checks preserve memory protections. The focused offline
suites pass. The owner requires accepted PRs to finish their fixes before
verified landing and closure.
[PR #6](Docs/plan.md#november24-pull-request-review-hold) integrates only the
setup keyboard shortcut and dialog text fixes. The owner retained the existing
[installer cleanup policy](Docs/windows_installer_20261007.md#current-migration-behavior).
The subsequent [mod safe list](Docs/windows_installer_20261007.md#mod-safe-list)
lets players keep selected DLL and ASI paths across setup runs. Cleanup still
applies by default.
[GitHub-only setup](Docs/windows_installer_20261007.md#github-updates) uses
the stable release payload ZIP and the selected folder's safe list. The
reusable setup EXE carries stock inventories only. Fresh installs fetch the
full payload and README. An installed version that matches GitHub checks
metadata only. Synthetic install, upgrade and repeat checks passed.
[Release 1.0.3](Docs/release.md#release-103--november-30-2026) published the
reusable setup and first online ZIP. GitHub Windows checks, exact-file scans,
public download verification and the production updater probe passed.
[PR #7](Docs/plan.md#november24-pull-request-review-hold) hand-merges Auto walk
feedback, destination browsing and field cues. Control and route updates use
native events, a one-update facing handoff and complete observations. Future PR
timing fixes follow the native-event requirement in AGENTS.md. Focused offline
checks pass. Gameplay remains pending.
[PR #8](Docs/plan.md#november24-pull-request-review-hold) adapts verified sphere
undo cues for Besaid and the Kilika and Djose entrances. All six manual trial
guides have offline regression coverage. Other sphere transfers still require
exact script evidence before they can drive automatic guide rollback.
[PR #9](Docs/plan.md#november24-pull-request-review-hold) uses the accepted
native targeting command for party HP and MP previews, including across
equipment, Change and new-turn transitions. Gameplay remains pending.
[PR #10](Docs/plan.md#november24-pull-request-review-hold) scopes the temporary
developer warp flag to the native action. Checked reads and active-controller
ownership protect unrelated bits. Offline checks pass. Gameplay remains pending.
[PR #11](Docs/plan.md#november24-pull-request-review-hold) adds localized
greyed-out field labels and a saved, default-Off Unavailable cue for verified
menu rejections. The follow-up reads greyed-out battle rows from the existing
native draw result.
[PR #12](Docs/plan.md#november24-pull-request-review-hold) retires the old
Frida runtime and 0.5 setup scripts. The native build shortcut, retained
offline tools and full debugging record remain available. The
[contributor guide](CONTRIBUTING.md) links the current build and setup decisions.
[PR #13](Docs/plan.md#november24-pull-request-review-hold) adds localized Sphere
Grid movement costs and inline unavailable speech, skips empty-node Autodetail
and adds an independent node-number setting. F6 guidance keeps the required
number. Local gameplay remains pending.
[PR #14](Docs/plan.md#november24-pull-request-review-hold) adds localized
Shift+Slash help for the frontmost screen and an F8 Help row. The shortcut
respects the keyboard layout and native bindings. Local gameplay remains pending.
[PR #15](Docs/plan.md#november24-pull-request-review-hold) adds localized,
visibility-qualified battle target ailments and the drawn Doom counter. The
native party HUD uses a separate status page from its HP and MP numbers.
[PR #16](Docs/plan.md#november24-pull-request-review-hold) adds a binding-safe
plain L repeat shortcut, including in open mod menus. Localized Help advertises
it when available.
[PR #17](Docs/plan.md#november24-pull-request-review-hold) extends native-state
Cloister progress and integrates the Djose approach, Bevelle and Zanarkand
sphere target, and F8 guide fixes. The guide and navigation list share type-only
chest labels and avoid announcing future socket uses in the destination list.
[PR #19](Docs/plan.md#november24-pull-request-review-hold) rearms the Thunder
Plains warning and Auto dodge at the next native tick-zero opening. A
same-count miss replay passes in both retained maps.
[PRs #21 through #30](Docs/plan.md#november30-approved-hand-merges) were
approved for hand-merge with the existing native-event and visible-information
rules. The review record links the landing commits and each acceptance decision.
[PRs #31 through #33](Docs/plan.md#november30-additional-hand-merges) stage
puzzle generator output, preserve Escape's Resume speech on native opening,
and name the two verified Via Purifico exits. PR #21's separate Steam HP
artifact remains an offline replay input only.

[Airship Proceed? choices](Docs/plan.md#november24-airship-proceed-confirmation)
are fixed in [PR #20](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/20).
Merge `71caf7b` is verified on `master`. The former overlay case fails on the
baseline and 487 focused offline checks pass with the fix. The contributor
reported gameplay success. The game is absent locally. Free Search list reports
are separate.

The FFX workspace now lives under the shared C-drive development tree. The
[path migration](Docs/plan.md#november24-workspace-path-migration) covers current
checked-in paths, installer tests, offline extraction tools and the Frida
launcher. See [path configuration](Docs/features/repository_content_20261020.md#configuration-and-guard-behavior)
for overrides. Historical artifacts and their recorded paths remain as evidence.

[Release1.0.2](Docs/release.md#release102--november4) is built, guarded-deployed,
packaged and [published Latest](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0.2).
807 installer/130 final-EXE dependency/20 scan-gate
checks, actual short/long install/reinstall, final launcher/startup,26 resources,
all7 installed hashes and unchanged INI pass. Exact EXE/ZIP/embedded DLL scans
report no detection; unsigned status and unresolved old download report remain
explicit. Source7387db8/tagv1.0.2 are pushed; draft and anonymous public downloads
match local SHA2566e43b43b…e015. User explicitly approved publication with the
documented limitations. [Single ledger](Docs/plan.md#november4-release102--scope-ledger)
is complete / Closed; receipts install/release-1.0.2-20261104, especially
publication-verification.json. Prior packages/releases/Closed work are preserved.

[November4 controller puzzle guidance](Docs/features/runtime/index.md#input-and-settings)
is complete / Closed, offline verified and guarded-deployed. View/Select, release,
then L1/LB reads selected guidance like F11 in supported field puzzles. An active
saved LB mod binding keeps priority; F8 Home, ordinary native/Grid controls,
one-shot hold/drain and stale/pressure handback are preserved. Real SDL/both
native decoders, seven SDL-owner cases, actual menu predicates and input/COM
checks pass; warning-free release build, exact-payload Defender and all7 installed
hashes pass, INI unchanged. No navigation/bake changes or new UI strings/INI IDs.
Actual hardware/audio pending; previous Closed systems/source remain intact.
[Single ledger](Docs/plan.md#november4-controller-puzzle-guidance--scope-ledger);
evidence Analysis/FFX/ControllerPuzzle_20261104/verification.json. No game/probe,
Tester Logs, saves, installer/publication, remote write or delegation.

[November3 Blitzball setup/possession repair](Docs/features/puzzles/minigame_completion_20261020.md)
and [equipment capacity menu](Docs/features/menus/equipment_overflow_20261103.md)
are complete / Closed, offline verified and guarded-deployed. Blitz visibility
recognizes all24
retained setup/match variants across loaded workers. Exact match completion uses
the live W23 clock regardless of possession/current worker; PR1's foreground fix
is adapted with attribution and existing membership/lifetime guards. Capacity
reads native window7 prompts/name substitutions, effective Keep/Discard focus,
equipment and I/Autodetail. Both173-hook profiles, profile/menu/settings/shared
utility checks and warning-free release build pass; all7 scanned/staged/installed
hashes match, INI unchanged, Defender reports no detection.144 native units/38
settings have current indexed coverage. Actual gameplay/audio remains pending.
No game/probe, Tester Logs, saves, remote write, installer/publication or delegation.
[Single ledger](Docs/plan.md#november3-blitzball-setup-and-equipment-overflow--scope-ledger);
evidence Analysis/FFX/SetupOverflow_20261103. Existing Closed work is preserved.

[November2 shop description/extra-info repair](Docs/features/menus/shop_details_20261102.md)
is Closed, offline verified and guarded-deployed. I/Autodetail read selected
modifiers first, then the visible compared character. U reads only the visible
comparison pane; independent default-Off Automatically read extra info is directly
below Autodetail in F8 → Miscellaneous. Both keys still repeat in every toggle
combination. Both173-hook profiles, menu/settings/input, warning-free release
build, exact-payload Defender scan and all7 installed hashes pass; existing INI
unchanged.38 settings preserve previous37 IDs/keys. Actual gameplay/audio pending;
no game/probe, Tester Logs, personal saves, installer/publication or delegation.
[Single ledger](Docs/plan.md#november2-shop-descriptions-and-extra-information--scope-ledger);
final523-input evidence `Analysis/FFX/ShopDetails_20261102/verification.json`.

[November1 Mushroom Rock/shared route repair](Docs/features/navigation/mushroom_rock_lag_20261101.md)
is Closed, offline verified and guarded-deployed.433 map assets/327 floors,
20928 original/current visibility/654 route comparisons and both173-hook reader
profiles pass. Sampled Mushroom routes54–390ms→5–22ms; same Sea/City long medians
79–301ms→5–14ms. Warning-free release-flavor build/exact-payload Defender scan,
all7 installed/staged/scanned hashes and unchanged INI pass. Native hooks/settings
and reachability pose-cache behavior retained; actual game/frame/audible response
pending. No game/probe, personal/tester save read, Tester Logs, installer/package,
publication or delegation. [Single ledger](Docs/plan.md#november1-mushroom-rock-lag-investigation--scope-ledger);
final evidence `Analysis/FFX/MushroomRockFix_20261101/verification.json`.

[Installer security follow-up](Docs/features/distribution/security_20261024.md)
is implemented and offline verified: system-folder native DLL lookup, real
publisher metadata and mandatory exact-artifact Defender packaging gate.
Original/rebuilt EXE/ZIP/all6 embedded DLLs report no detection;807 source,
130 dependency,20 gate checks and actual89/307-character install/reinstall pass.
All26 resources/424 native inputs match deployed1.0.1; no game deployment/launch.
The reported Edge download detection remains unresolved; no threat/file name
was supplied, Edge is unavailable and trusted signing is not configured.
The1.0.1 replacement candidate stayed local; the user later explicitly approved
the hardening's distribution in1.0.2 with the report unresolved. No external
vendor-submission authorization is inferred. Original1.0.1 preserved;
candidate ZIP SHA25689efe9c345b5845803fd517c8e0015b1bbee064ced2ef26d3e62830d088336f0.
Evidence/review request: `install/defender-20261024`. No protections changed,
Tester Logs, sample uploads or publication occurred in that October24 task;
no delegation. The October23 receipt below is historical; its asset is unchanged.

[Release1.0.1](Docs/release.md#release101--october23) is built, guarded-deployed
and [published](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0.1).
Source5dc8cf6/tagv1.0.1; final installer/ZIP, draft and anonymous public downloads
match SHA256d38fdcd355f52f0de1891f765c66f24a51353aedc3b5e69d023ba54201218f52.
It includes destruction-sphere flag retention and all-eight-language launcher
navigation/settings restoration. Besaid collection is gameplay-confirmed; remote
Baaj Ruins unlock without warps and actual launcher/audio remain pending.
Zanarkand was already present in the supplied save despite a missing-sphere
report. Release excludes the console and supersedes the earlier delivery holds
below. All7 hashes/26 resources/5 ZIP files, source805/dependency130 installer
assertions and actual short/long installs pass; INI/published1.0 ZIP unchanged.
[Receipt](install/release-1.0.1-20261023/verification.json).
Luna player docs reviewed/corrected by Sol; all technical work retained by Sol.

[Launcher language/settings repair](Docs/features/distribution/launcher_languages_20261023.md)
is complete/offline verified and staged. The old English-only attachment gate
reproduces Japanese failure; all eight startup locales/seven actions and64
settings transitions pass the real-adapter/PRISM surrogate after repair.
Warning-free dev build retains console,419 prior inputs unchanged plus new label
header. Installed seven-file console payload/config/settings/1.0 ZIP unchanged;
deployment held while user tests. Real launcher confirmation pending. Approved
read-only MetaMenu.vbf evidence remains outside Git; no game launch/probe or
Tester Logs. [Receipt](install/launcher-languages-20261023/verification.json).
Exit direction behavior is left unchanged at the user's October23 request.

[Current developer console](Docs/features/runtime/console_f1_20261020.md#october23-current-development-console-delivery)
is enabled and guarded-deployed at the user's request. Default development build
is warning-free; isolated console host, both preflights and all7 installed hashes
pass. All420 prior verified source/test inputs unchanged; October22 flag repair
retained. [Receipt](install/dev-console-20261023/verification.json).
Shift+F1, `warp besaid` or `warp zanarkand`, Enter: ordinary entrance0 transitions,
no forced story/sphere setup; native destination entry scripts run normally.
Settings/1.0 ZIP unchanged; no agent game launch/probe/warp or installer rebuild.

[October22 sphere-flag follow-up](Docs/features/puzzles/destruction_flags_20261022.md)
checks Besaid first, Zanarkand second. Named Summon save still0x3E: only Besaid
missing. Auto now verifies an exact owned final chest RET and retains its Baaj
bit before completion, preserving other flags. Original1536 bytecode cases,
both native384-case matrices, both173-hook readers, warning-free build and
guarded deployment pass. All7 installed hashes verified; INI/save/1.0 ZIP
unchanged. [Receipt](install/destruction-flags-20261022/verification.json).
Historic missing-flag cause is not proven by the save. No save edits, game
launch/probe, Tester Logs or installer/publication work. Gameplay pending.

[Release1.0/current procedure](Docs/release.md): user superseded deployment and
installer holds, requests final1.0/public repo/GitHub ZIP publication following
FFPR Core. Warning-free1.0 native build guarded-deployed; all7 hashes, both image
profiles,1.0.0.0 metadata, installer source/actual dependency and short/long
install/reinstall,26 resources and exact five-file ZIP pass. Current evidence:
`install/release-1.0-20261021`. ZIP SHA256
`768c49042b3c73966a97656ed0f22973402860c908614b0b90d17ddd49a2963d`.
Settings/prior releases preserved; gameplay pending; no game launch/probe.
Publication is complete: [public Latest1.0](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0),
source625af61/tagv1.0; verified draft and anonymous downloads match the ZIP hash.
After CLI DELETE403 the user manually deleted old private ID1191559099.
Authenticated404 preceded new private ID1428963798, clean master/three tags,
all32 known removed objects404, then public visibility/publication. Physical
GitHub backup erasure is not claimed. Recovery remains outside Git in
Analysis/FFX/RepositoryCleanup_20261021. The user chose unchanged replacement
permissions; no collaborator invitations. [Evidence](Docs/features/remote_cleanup_handoff_20261020.md).
GitHub README formatting was corrected in71ac394 with short paragraphs/semantic
lists; actual published HTML verified. Packaged README/installer/ZIP/tag unchanged.
Future release
requests include commit/push/tag/draft download verification/publication; Dropbox
is historical. Luna supplied bounded1.0 player docs; Sol reviewed, corrected
wording/format and owns implementation/deployment/verification. No Astra.

Earlier implementation checkpoints below retain their initial holds; the1.0
request and deployed/package state above supersede those holds.

[HP/MP follow-up](Docs/features/battle/hp_sources_20261021.md): H and targets now
read committed native totals, replacing stale/uncapped action scratch values.
Percentages and maximum preferences preserved. Switch's effective maximum is
verified against original getters, renderer and native capacity doubling
(4618 base→9236 effective; genuine6116 current). Both173-hook profiles, real
owned status worker, warning-free release build and both image preflights pass.
Current source/payload receipt: `install/battle-hp-20261021/verification.json`.
The user's deployment hold persists; installed modules/settings/releases remain
unchanged. Installer held; fresh gameplay pending. HP work retained by Sol.

[Current speech repairs](Docs/features/battle/seymour_amount_prompts_20261021.md):
Mortiphasm elements/turning mechanics, Spare Change/Yojimbo amounts/decimal step,
native parameter prompt/Yes/No, Formation active/reserve and both learned-mode
name substitutions are implemented and offline verified in both173-hook profiles.
Warning-free release build and installed-image preflight pass. The user explicitly
holds deployment while playing; staged payload is ready, no modules replaced.
Installer remains held. [Prior repair receipt](install/battle-prompts-20261021/verification.json).
Own current log beside FFX.exe works; sandbox showed a stale empty view.
Use real host view for log/process checks. Seymour asset read was approved.
Luna gpt-6-luna supplied bounded popup/Formation edits; Sol corrected ABI/fixture
errors, integrated/reviewed and ran original-data/native/worker checks. No Astra.

Active source: `src/native`, x86 dinput8 proxy and PRISM. Start with the
**[complete feature index](Docs/features/index.md)** and
[design/status register](Docs/features/status.md). They link source/data flow,
thread/lifetime ownership, controls/settings, native evidence, safe extension and
verification limits. [Source map](Docs/features/source-map.md) covers144 native
units; [settings](Docs/features/runtime/settings.md) covers38 persisted options.

Packaged release: **0.5.9**, requested after the minigame investigation to unblock
testers. Warning-free release build, guarded deployment, single installer/ZIP,
805 source/130 actual installer assertions and short/long install/reinstall pass.
[Refreshed release receipt](install/nucleus-prearm-20261020/release-verification.json).
Dropbox replaced; its link was sent to Dylan through native desktop Discord,
verified in message history. Attachment picker closed; no browser login.
Previous releases/settings/saves preserved; console excluded; no publication.
Current local **0.6** adds all four documented completion assists: all Calm Lands
training/perfect Catcher, Remiem first-win/next unearned chest tier, both butterfly
courses/current phase, and Blitzball win after a confirmed live Action Commands
choice. Independent saved default-Off F8 → Miscellaneous options appear before
starting. [Implementation, native mechanisms and limits](Docs/features/puzzles/minigame_completion_20261020.md).
All9 original variants/64 Remiem flags/score-choice-story bounds, settings/menu,
both171-hook readers and native regressions pass. Warning-free release-flavor
build (console excluded) guarded-deployed; all7 hashes and329 source inputs
verified, INI/package hashes unchanged. [Delivery](install/minigame-verification-20261020/verification.json).
Gameplay pending; **HOLD installer rebuild/package**. Prior0.5.9 package preserved.
Prioritized [accessible checks](Docs/features/verification.md#optional-minigame-completion-06).
Luna supplied bounded settings/menu/tests/player docs; Sol reviewed, corrected
fixture indexing and wording, validated/integrated/deployed; no Astra.
Sea of Sorrow is now user gameplay-confirmed; later Sin testing is left to a tester.

Earlier Cid repair and Baaj diagnostics were guarded-deployed from warning-free
developer source: [receipt](install/dev-console-20261020/cid-baaj-verification.json).
Both171-hook reader profiles pass all64 treasure-flag combinations in both
callback proofs and540 original native endpoint comparisons each. Six labels
match original temple treasure writes. Macalania's qualified cleanup-only
unavailable branch is now recognized. [Baaj mechanics, evidence and current-save correction](Docs/features/navigation/baaj_seals_20261020.md).
The installed Baaj slot0 was read directly and exactly matches the named
Summon file. Earlier older/different-save wording was wrong. Latest user gameplay
confirms Besaid starts/remains inactive because its treasure is missing, and all
eligible seals work. User accepts the result: Baaj report CLOSED. Final door
opening with all six treasures was not tested. No further capture requested;
bounded native flag/counter diagnostics remain deployed for a future recurrence.

Development-flavor builds provide Shift+F1, `warp 196 0`, Enter. The current
installed0.6 uses the release flavor and excludes the development console.
Exclusive key ownership prevents native turbo leakage, including queue pressure,
focus/console transitions and held repeats. Plain F1 passes through.
[Console/input](Docs/features/runtime/console_f1_20261020.md).
[Free Search audio lifetime repair](Docs/features/puzzles/airship_audio_20261020.md)
and [Shift+M/F-key/Password controls](Docs/features/puzzles/airship_keys_20261020.md)
remain deployed. Exact audible producer and fresh gameplay remain unconfirmed.

[Repository/source boundary](Docs/features/repository_content_20261020.md): original
archives,32 replay bodies and pre-cleanup history are outside every Git tree.
Guarded tools/tests use `FFX_EVIDENCE_ROOT`; mod adapters retain no original
bodies. Sanitized history and current mod source are public in the replacement;
all32 known removed objects404. [Documentation audit and delegation review](Docs/features/documentation_audit_20261020.md).

INI, named saves and0.5.7/0.5.8 ZIPs preserved. The preserved0.5.9 package remains verified; local0.6 gameplay testing is pending.
No game launch/control/probe, Tester Logs or registry repair.
Heartbeat PAUSED;2% remaining stop retained. Free Search Y investigation remains
deferred. Full mod UI localization/HRTF and
other unimplemented scope stay explicit in the register. User-side prioritized
checks: [verification](Docs/features/verification.md).

[Cid/Wakka repair](Docs/features/navigation/airship_cid_20261020.md) is implemented,
offline verified and guarded-deployed: actual actor identity, story-independent
presence, current pose and selection transfer. Both171-hook profiles cover four
original variants and actual command selection across movement/worker transfer.
Gameplay confirmation remains pending; no running-session replacement occurred.

[Sea of Sorrow repair](Docs/features/navigation/sin_sorrow_routes_20261020.md): implemented, offline verified
and guarded-deployed. Original floor/callback replay now detours around reverse
ledge crossings; spoken paths preserve bends. Both171-hook profiles, six critical
routes/all16 event states, reachability, beacons, Auto walk and native actions
pass. Receipt: `install/sin-route-20261020/verification.json`. User confirms the
Sea of Sorrow repair works in gameplay on October20.
[Nucleus optional collection](Docs/features/puzzles/sin_collection_20261020.md) is implemented, offline verified and guarded-deployed: F8 →
Miscellaneous → Sin object collection → Collect objects automatically. Default
Off, saved across entry/battles/restarts; menu visible only on all Sin maps,
actual assistance only in the exact Nucleus resource/both room aliases. Original
native control/reward/count10 progression is preserved. The missing-menu/lifetime
follow-up passes fresh component/menu/settings/both171-hook reader profiles,
warning-free build, guarded deployment and installer/ZIP verification.
[Delivery](install/nucleus-prearm-20261020/release-verification.json).
[Later Sin gates](Docs/features/navigation/sin_late_obstacles_20261020.md): stale retained routes and queued movement repaired/deployed; native
remaps immediately pause input while a fresh route replans. Both171-hook reader
profiles, original/native component hosts and warning-free build pass. Gameplay
pending. User-approved exact City/Nucleus floors pass56210 original-native
predicate comparisons,192 City routes/all64 gate states and all40401 Nucleus
candidate positions. Four missing City platform boarding stops are now listed
when natively enabled; both reader profiles and warning-free build pass.
[Latest guarded delivery](install/sin-maps-20261020/verification.json): all7
hashes match, settings/named saves/ZIPs unchanged. Full ride/gameplay pending.
Originals remain outside Git. These changes are included in verified0.5.9;
no game launch/control/probe.
