# R06 animation runtime substep

Status: partial R06 implementation; R06 acceptance remains open.

The native draw path now samples production clips into independent NPC palettes
and the arms palette. Snapshot clocks own animation time; repeated render samples
do not advance gameplay markers. The presentation context retains skeleton and
clip assets until teardown, and startup fails if required skinned assets are absent.

The original regression failed because the arms palette remained identity while
the fire animation was active. It passes after connecting the sampler. Tests also
cover independent actors, repeat sampling, death visibility, invalid times and
allocation failure rollback. The full startup allocation sweep now reaches success
after testing every preceding failure point; its bound was raised from 512 to 2048.

Validation: compliance 0 violations; Ninja Debug succeeded; full CTest passed
365 suites, 987 cases and 619158 assertions; git diff --check passed.

Native image: [variant 6](../screenshots/fps_r06_animation.png).
Binary/config/scene hashes: [evidence manifest](fps_r06_animation_evidence.json).
This single frame establishes native mesh rendering, not motion acceptance.
It also shows overlapping HUD labels and an oversized tracer, still open in R11/R13.
The cooked five-joint rig uses heuristic weights; source rig fidelity remains an
explicit content acceptance concern despite replacing the former triangle meshes.

Still required for R06: connected obstacle-aware navigation, validated navigation
settings, source clip marker timing, distinct crawler pose, collider/head/bounds
alignment, generation/slot reuse tests and motion evidence.

Self-audit: domain ownership and dependency direction checked; no frame allocations
were added; no render-side damage or ammo writes; bounded palette copies; reverse
startup rollback and asset lifetime covered by the OOM sweep. Constants and VFS
config remain outside runtime source literals. All added modules have paired tests
and explicit CMake/suite registrations.

Timing follow-up: bootstrap now reads the attack marker, attack/hit/death durations
from acquired clips and copies POD timing across restart/spawn. Nonlethal hits enter
HURT/HIT and recover after the hit clip. Death clocks interpolate within matching
generations. Old runtime failed eight assertions in the new bootstrap regression;
repaired Debug and native variant 6 capture pass. Full CTest: 366 suites, 993 cases,
619228 assertions. Rig fidelity, per-kind poses and motion acceptance remain open.

Source rig prerequisite: reset_to_bind previously assumed identity local transforms.
A translated, rotated, reflected hierarchy failed 26 assertions on old code. The
repair reconstructs local bind TRS from inverse bind matrices, rejects invalid
parents/singular/sheared transforms and caches bind locals during presentation
startup. General affine decomposition has reflection/rotation roundtrip tests.
R05 source rig acceptance is reopened: actual source rigs contain 18/49 bones,
whereas the current cooked content uses five heuristic bones.

Shared dimensions follow-up: GPU source bounds/model scale, combat AABB, melee
center/radius, NPC sight/movement radius and HUD head anchors now consume the same
per-kind profile. Actual GPU command model heights are asserted. Old source failed
2 draw-height, 2 HUD anchor and 6 combat extent assertions. Crawler pose is still
open; this change does not claim crawling motion acceptance. Full Debug CTest:
366 suites, 997 cases, 629234 assertions.

Spawn parity follow-up: level and scenario initialization share fps_monster_spawn.
The scenario previously overwrote acquired clip timings with defaults. The new
regression fails on old scenario code. Slot reuse gets a new generation and reset
clock; failed timing validation changes neither actor nor generation counter.

Fixture registration follow-up: GPU tests now copy and parse the production asset
manifest through VFS and install its typed skeletal records. The duplicate manifest
literal and skeletal URI list are removed. This keeps fixture/runtime asset coverage
aligned as new clips are added.
Full Debug validation after fixture update: 367 suites, 998 cases, 631611 assertions;
compliance 0 violations; git diff --check passed.

Training target lifecycle follow-up: the fixed-step game entry now advances training
hit/death animation without AI movement or damage. Initialization constructs its
animation controller; reset changes generation and clears stale replay/death state
while preserving acquired timings. Mission kill/victory exclusion remains tested.
The old game entry fails the retained death-clock regression.

Crawler posture follow-up: validated pitch/lift settings produce a low forward
posture over authored source bone motion, with death fade and matching culling.
This is a posture layer, not four-limb IK. Required scenario actor-kind/pitch fields
and native variant 9 make it reproducible. Missing/out-of-range settings fail; old
upright-only rendering fails the posture regression. [Native frame](../screenshots/fps_r06_crawler.png)
and [capture hashes](fps_r06_crawler_evidence.json) establish the distinct silhouette.
Final motion acceptance remains open.

Terminal death follow-up: NPC stepping moved into fps_monster_simulation. Victory
and game-over updates finish only dead actors without score/health/AI changes;
pause freezes the clock. Acquired death duration bounds it. Despawned living actors
do not become death ghosts. The old game entry fails three runtime assertions.

Native terminal integration: the module callback previously returned before stepping
death presentation; the scenario reopened an identical feedback tick after victory.
Both actual entry points are repaired, and old-source regressions fail 1 module and
3 scenario assertions. Presentation dispatch/terminal snapshot updates are split
into fps_game_module_presentation to keep the module below the 240-line threshold.
Required scenario training_target distinguishes stationary non-mission targets.
The native terminal snapshot now succeeds; final motion acceptance remains open.

Bar anchor follow-up: each kind derives its HUD anchor from the shared body top,
so the bar clears the head instead of crossing eye level. The regression first
failed for all three kinds. Body bounds remain the common source of dimensions.
