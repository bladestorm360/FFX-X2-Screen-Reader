# Navigation, route validity, audio and movement

[November1 Mushroom Rock/shared route repair](mushroom_rock_lag_20261101.md) is
offline verified and guarded-deployed:433 map assets/327 native floors audited,
20928 visibility/654 route comparisons and both reader profiles pass. Private
visibility acceleration retains exact routes while reducing sampled long-route
cost substantially. Actual game/frame/audible response remains unconfirmed.

Airship Cid identification and offline verification are **complete**; guarded deployment is complete; gameplay remains unconfirmed. Both reader profiles pass actual capture, selection, movement and worker transfer. [Airship Cid identity and tracking](airship_cid_20261020.md) records the native/model identity, live actor handling and test limits.

The Baaj report is closed by user gameplay confirmation: Besaid correctly remains inactive without its treasure, and every eligible seal works. Final door opening with all six prerequisites was not tested in this save. See [Baaj evidence and confirmation](baaj_seals_20261020.md).
## Bevelle ride assistance

With Auto walk enabled, the guide's explicit path request may assist the
selected rail ride. Guide reads and native step completion update speech
without granting ride consent. The entrance crossing uses the already
approved walk and W39 action. At later platforms the player still performs
the verified W38 boarding direction.

The preparation owner hands off the selected objective, script allocation,
generation and request revisions. The input owner uses current junction
geometry, script values and exact prompt ownership before contributing
the native Confirm edge. It limits the scan to the junctions used by the
selected objective and stops at the intended landing or on physical
takeover, context, input or setting invalidation. A new explicit path
request is required after cancellation. Manual guidance explains boarding,
junctions and the optional rail call point.

## Identification and observations

`navigation.cpp::installNavigation` connects query input, native movement/actor/
interaction events, owned observations, reachability, pedestal and Auto walk.
`navigation_observations.cpp` captures the native scene; `navigation_scene.cpp`
prepares entities from owned parts/actors/worker interaction facts. Scene bounds
are500 workers,128 actors,64 physical parts and32767 vertices/triangles each.
These are transport limits, not claims that every room reaches them. Allocation,
worker/header, physical-part extent, epoch, scene and player/control identity
must match before ready facts are admitted.

`atel.cpp`, `atel_memory.cpp`, `nav_exits.cpp`, `exit_labels.cpp`,
`navigation_targets.cpp`, `navigation_labels.cpp` and generated/hash-qualified
catalogs identify exits, NPCs, events, objects, save spheres, shops and chests.
Native active channels/useful entries, actor binding/hidden/readiness and actual
interaction geometry determine whether a candidate exists. A nested warp in an
event is not automatically the event's category. Save spheres were audited across
all retained maps; same-room lift/door interactions are not assumed absent.
Stable worker/entry identities preserve numbering as other targets disappear.

The user's October18 exception permits reliable map/code/developer/HUD names
for **pathfinding identification** before a visible name reveal. It does not
permit invalid routes, invented entities or treasure contents. Treasure labels
remain type-only. New Yuna sphere and Dome staircase labels use exact retained
script length/checksum and entry2; native activation/collection remains in charge.

See [catalog and save-sphere audit](../../save_sphere_audit_20261009.md),
[exit/arrival identities](../../exit_status_swimming_20261009.md),
[map asset audits](../../navigation_asset_audit_20261007.md),
[native field activation](../../open_issue_repairs_20261012.md), and
[October18 missing events](../../dylan_reports_20261018.md).
`publishFieldArrival`/`announceMapArrival` require completed native load plus a
valid initialized controlled actor. Saved room numbers alone do not trigger an
arrival. Repeated genuine arrivals are preserved.

## Routes and validity

In Macalania Woods, walk into the starter butterfly to begin the hunt.
On both courses the game takes field control and disables the starter's
collision before it sets the hunt-active flag. During that interval the
reader pauses the starter beacon. The active flag retires the route silently,
and the hunt announces “Butterfly hunt started”. If control returns with the
hunt inactive and the starter still unavailable, navigation reports the loss.
An explicit Backslash request can answer “within start range” while a copied
observation still shows an enabled starter overlapping the player.

At the Mushroom Rock Plateau, selecting the Statue routes to the lift's Up
control when the Statue is on the other floor. Press Confirm at the lift.
After the ride, request the route again for the walk to its talk zone.
The return control is named Lift down. The game calls the outbound ride
Up even though its destination has a more negative Y coordinate.

The retained `kino0000` scene has walking routes to the lift from entrance
positions 0, 1 and 4. Positions 2 and 3 reach the Precipice and Ridge exits
on a separate component. With Hide unreachable destinations on, the Statue
stays hidden there. Only entrance 0 has a captured player and floor state.
The other positions were replayed on that same mesh. The ride, arrival and
speech still need gameplay confirmation.

In the Calm Lands, Exit 4 to Remiem Temple lies beyond a scripted chocobo
jump. In both verified `nagi0000` variants, W26 talk entry 2 checks the
mounted bit (saved byte 0x80, bit 0) and requests W72 entry 10. The game
moves the player to the landing. W101 entry 4 then crosses to room 290.
When the exit has no walking route and the live feather does, the Exit row
routes to the feather's Confirm zone. After the jump, request the same route
for the crossing. Both passages retain the selected target's identity,
name the physical prerequisite on arrival, and explain the required
interaction after the directions. The contributor
confirmed the mounted jump, temple entry and outbound lift on the submitted
build. Integrated gameplay and the return lift remain unconfirmed.

October23 clarification accepted by the user: list distance/bearing points to
the stored exit reference position; the route instead chooses a reachable
crossing of its native trigger area. These endpoints can produce different
directions near a wide exit. Both use the shared camera-relative direction
conversion. The user explicitly requested leaving exit behavior unchanged;
the two reported Baaj routes were not independently measured at that position.

The [Sea of Sorrow repair record](sin_sorrow_routes_20261020.md) documents the
implemented directed-event route constraints and bend-preserving speech change.
Source-free checks and the warning-free final developer build pass; guarded
deployment is complete; the user confirms Sea of Sorrow works on October20.
The later Sin gate repair and optional Nucleus collection module pass their
offline route/input/native-reader checks and warning-free build, and are
guarded-deployed. Approved exact City/Nucleus floors now pass original native
collision replay, including192 onward/return routes across all64 gate states.
Four missing platform boarding stops pass both reader profiles and are deployed;
full ride/gameplay confirmation remains pending.
See [later Sin obstacle audit](sin_late_obstacles_20261020.md) and
[Nucleus collection](../puzzles/sin_collection_20261020.md) for their separate status.

`nav_memory.cpp`/`nav_geometry.cpp`/`nav_zones.cpp` decode copied collision and
target shapes. `navigation_intents.cpp` and owned computation connect player
position to the actual usable interaction zone. The same committed route feeds
spoken path/distance, beacon, reachability and Auto walk. Avoid an independent
straight-line reachability shortcut in one consumer.

Native collision83E4E0 plus both switch tables establish dynamic group rules,
including aliases48..63 and the strict64 boundary. Captured remaps and actor
flags are evaluated against the real geometry; unsupported/unready data stays
unresolved instead of becoming passable. `reachability_capture.cpp` and
`reachability_worker.cpp` keep context/target identities with each result. The
default-Off Hide unreachable filter uses completed reachability results.
Pending or unknown data, interaction controls and the current guide target
normally stay listed. A verified closed Besaid gate can hide its destination
while the setting is on. The next field command uses fresh room state to show
targets behind an opened gate. Matching results survive a compatible refresh.
A change in native activation, geometry, pose, gate or epoch invalidates the
applicable old result. The puzzle guide can still be consulted separately.
An empty/no-path result must propagate to every route consumer.

The Besaid entry glyph enables the door glyph. The door glyph opens the sphere
corridor. The sealed sphere door then exposes the hidden recess. Using that recess
exposes the Destruction Sphere. Wall symbols and the treasure chest have their
own native prerequisites. Only the verified `bsyt0100` script receives these
additional list gates. This uses copied room flags that the guide already reads.
[Besaid filter checkpoint](../../plan.md#december17-besaid-destination-filter).

Water/depth routing is a three-dimensional transition problem. `swimming_route.cpp`,
`swimming_navigation.cpp` and generated Gagazet cross-water links join verified
water sections to their dry cave crossings; the path is not a direct swim
between disconnected pools. Native party preparation and story/puzzle gate
initializers still open the physical passage. Spoken direction/distance is a
presentation transform; Partial steps only changes rounding, never route
geometry or cue precision. Preserve native world/camera axes and interaction
endpoint height rather than flattening every floor onto X/Z.

Evidence: [reachability pipeline](../../reachability_filter_20261012.md),
[Besaid/no-path correction](../../help_navigation_quit_20261015.md),
[swimming progression](../../swimming_progression_20261009.md),
[Via swimming](../../via_swimming_blocker_20261012.md),
[Gagazet return/cross-water bake](../../gagazet_cave_20261016.md).
`navigation_asset_audit_20261006.md` and retained Offline scripts explain baked
data provenance. Regenerate/check the affected real map, including dry/wet and
gate states, rather than adding an unverified global passage.

## Audio

`nav_cues.cpp` owns a bounded POD route leg and camera-relative cue facts.
`wall_cues.cpp` computes walls from owned geometry. `nav_audio.cpp` receives
bounded commands and alone synthesizes/mixes the SDL stream after the physical
SDL owner establishes audio readiness. Native actor/movement callbacks do not
open devices or wait for computation/audio. Generation/context and independent
preview, warning, arrival, timing and position cancellation retire stale sounds.
Settings, focus, pause and route loss gate each relevant sound.
Wall tones use the copied field geometry even when the player has no selected
destination. A discrete camera cut during a live route speaks only the current
leg. The default-Off Camera change cue also announces sudden cuts outside a route. The cut
uses its own speech request so a movement key can cancel older speech without
discarding a subsequent cut. Further input still cancels the queued cue.
Incremental camera movement and camera changes while the native field
control is unavailable do not trigger speech.

The current implementation uses stereo left/right, distinct rear pitch and
proximity/rate. Beacon and wall volume/range are separate; Arrival requires an
enabled beacon and actual final destination. Blue butterfly/race pickup cues,
red hazards and manual timing tones have independent gates. October18 Gagazet
launch tones add their own cancellation and reject commands older than100ms;
this is an obsolete-cue cutoff, not a hardware latency guarantee.

Full HRTF3D playback and a separate global sound/HRTF UI are not present in this
existing implementation; do not claim the maintained new-mod baseline is already
implemented. `audio_sample.hpp`, embedded resources and SDL license/runtime are
deployment dependencies. [Audio/route ownership](../../navigation_blitz_autowalk_20261007.md)
and [SDL owner evidence](../../sdl_owner_20261012.md) cover the current pipeline.
The real dummy stream fixture tests production mixed samples/gates; fake SDK
ownership tests and component timings remain separate from audible gameplay.

## Movement

For manual movement, the Installed profile can report a collision even when
the player slides along the wall. The optional hook requires a unique match
at the verified address. During the player move it copies at most eight edge
pairs. On return, a new press, a turn or a different wall can announce
“Movement blocked”. Adjacent edges sharing a vertex and bending by at most
45 degrees count as one wall. A short digital diagonal folds into the turn.
After a longer diagonal, one more input sample distinguishes a turn from
two keys released across consecutive polls.

If the hook is unavailable, movement uses requested and accepted travel.
This fallback also covers an actor push without a wall hit. It compares
travel over 8, 16 and 32 updates to detect a pinned player despite jitter.
The nearby wall tones remain independent.

`auto_walk.cpp`, `movement_keys.cpp`, `game_binding_input.cpp` and input assist
adapters use approved native input routes. Auto walk defaults Off; speaking its
path is a separate default-Off setting. Ordinary movement cancels immediately;
menus, dialogue, focus loss, combat, stale context, route loss and stall cancel.
Arrival does not automatically interact. Native input handback must survive
worker/SDK failure without waiting for a mod result.

The native control-disable event owns immediate handback for scripted
transitions. On ordinary arrivals, the worker can extend the approach by up to
one step, using a single clear segment inside the validated interaction zone.
Talk arrival waits for a stationary released pose and native facing before
speech or audio. A late drift can use short corrections along a checked
final leg. The final check still requires the controlled actor and valid
interaction geometry. Pedestals keep their native push position.

A stopped walk reports its reason without interrupting other speech. Native
control loss releases movement immediately, even when no dialogue follows.
A confirmed arrival uses the destination announcement. Each straight-line
distance uses X and Z. The route can be much longer when the destination is
on another level. A shortcut between levels must cross the connected floor
edges in order. Progress is measured against the current waypoint.

A blocked talk route can request one fresh worker route from the current
position. The request identifies the existing route, so a sphere recess
cannot turn into a push on the same worker. Movement stays released until
the replacement is ready. The existing 600 ms recovery bound applies.
The Macalania sphere recess uses the native pedestal clearance and the
negative Z face, or positive Z on the walkway. The guide and arrival use the
current camera for socket and push directions. A camera turn can change the
words for the same face. Follow the directions at arrival.

The first mound and lower bridge support both use W29 side 2. At e0a1
the script requires the player to be more than 2 and less than 9.6 units
behind the pedestal on Z. At e283 it checks for 15 matching input updates.
If the player coasts behind the stand, holding the push control requests
a corrective walk. The same held approach keeps its previous arrival cue.
Reaching the stand hands movement to the push without a cancellation cue.
A real cancellation or failed walk still reports its reason.

Development builds log the copied camera yaw for the pedestal guide and
arrival in degrees from positive Z toward positive X. The guide names the
socket face. Arrival uses the actual player offset, also included in the log.

The active guide says "Bridge restored" once when mcyt0500 flag 0xca rises.
W29 sets it after W18 entry 27 waits for effect 9 and opens wall 56. Loading
an already restored bridge stays quiet.

When a walk reaches the correct Djose or Macalania push stand on the same
floor, an earlier turn around the pedestal no longer draws the player back
out of the stand. The side rectangle and floor checks still apply.
The native walk starts from the leg approved for that request. If the worker
is publishing a new leg, steering stays released until a complete read.
A cleared route or changed map still invalidates the previous leg.

In Macalania, approach the center of the push stand in short steps. Hold
the announced push control until “Pedestal push complete.” The first
“Pushing pedestal” announces assisted input. Releasing before the game
starts the motion cancels assistance and explains how to request the
route again. Once the game starts the motion, release stops assisted
input and leaves the completion announcement armed.

The first complete observation that lacks the destination invalidates the
current synthetic input. The next complete observation either supplies the
target again or retires the route. Incomplete or blocked observations do not
count as missing destinations.

Destination browsing keeps native row identity while selected. An explicit
rescan sorts by current distance. With Menu indexing enabled, agreement
between complete observations and completion of the current filter check
permit position speech. Trial controls, chests, save spheres and the active
guide target stay listed. Reachability results can be reused for the same
exact pose, geometry and target facts. Room script binding changes retire
prior verdicts.

Offline coverage exercises the existing native input adapters, copied route
and reachability workers, a collision-gated final approach, and real SDL
dummy-stream mixing. Retest ordinary Confirm after arrival in Djose, the
destination list during a Besaid choice and after a trial state change, and
camera guidance around real view cuts in Macalania and Zanarkand when the
game is available.

`pedestal_input.cpp`, `pedestal_keys.cpp`, `pedestal_state.cpp` and
`pedestal_rules.cpp` track the native held-pedestal mode/interaction geometry.
Push/crossing/recess targets differ; a held pedestal cannot be treated as
ordinary free-walk input. [Pedestal input](../../pedestal_input_re_20261007.md),
[movement evidence](../../pedestal_movement_re_20261007.md) and
[current trial rules](../../trial_entry_followups_20261016.md) retain the exact
native bodies, transformations and validation. Do not bypass the Bevelle rail
pedestal requirement when adding a solver trigger.

## Extension and checks

Add identification through the qualified catalog/native name path, actual useful
entry and live zone. Preserve native active/hidden/collision and treasure rules.
Add route types through shared geometry/owned scene facts so filter, speech,
audio and walking agree. Worker jobs carry copied data, cancellation/version and
bounded computation; native callbacks perform bounded observation only.

Run `run_tests.bat --readers`, `--reachability`, `--navigation-geometry`,
`--navigation-audio`, `--pedestal`, `--native-actions` as affected. Tests include
original collision and script predicates, stale ownership, disabled/re-enabled
events, strict endpoints, disconnected floors and water portals. Controlled
poses, native API adapters and fake SDK callbacks are documented dependencies.
User confirmation after a known game build is still required for actual movement,
audio reaction and unusual maps. Installer/archive preservation is independent.

The October20 [Free Search audio repair](../puzzles/airship_audio_20261020.md)
supersedes release0.5.8's temporary blanket airship mute. The native permission
uses room382 or M's active search flag, with transition cancellation; the mixer
also checks each pickup's current generation and original category toggle.
Invalid field/race/butterfly loops are refused in search, while explicit
previews and separately gated events work again. This is offline verified;
the user's actual audible source and both menu routes await gameplay confirmation.
The [deferred Y question](../puzzles/airship_password_20261019.md#deferred-y-coordinate-question)
is unchanged.
