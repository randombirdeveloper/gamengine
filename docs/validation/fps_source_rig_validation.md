# Source rig cook repair for R05/R06

The five-joint heuristic cook is replaced by Blender source rig export. Arms retain
49 bones and 3438 seam-aware vertices / 17328 indices. NPC retains its 18-bone
hierarchy and 4843 vertices / 23826 indices. Inverse bind matrices, source sockets,
UV atlas coordinates and normalized source weights are exported, with up to four
influences per vertex. Thirteen clips are baked from authored source pose profiles.

The hospital source has an absent original armature modifier and a later custom
rig. Some vertices lack custom-rig weights. The NPC import profile explicitly maps
82 anatomical original vertex groups onto named custom bones, combining their
existing weights only where native custom-rig weights are absent. Native source
weights take priority; six cooked NPC vertices require this fallback, zero arms
vertices do. Coincident skin seams share averaged/normalized source weights to
prevent animated cracks (672 NPC and 14 arms vertex entries adjusted).
There is no height/side bucket weighting. Unbound vertices fail the cook.

Profiles and per-clip authoring data are in data/manifests/fps_rig_sources.
The source-rig provenance files record bone names, source/profile hashes, counts
and Blender version. fps_skeletal_provenance.json also hashes clip profiles, tools
and every cooked binary. Existing asset attribution records remain authoritative.

Reproduction uses Python with cook_fps_skeletal.py and three required arguments:
--blender points to Blender 2.79, --npc-source to hospital.blend, --arms-source to
FPS_pack_free.blend. Both sources cook in a temporary build directory before any
production asset is copied. Blender script failures have a nonzero process exit.

Two complete cooks produced identical binary hashes. Injecting a missing source
socket bone failed the cook and preserved all production asset hashes. The old
five-bone skeletons fail four assertions in the new source-rig regression.
Tests verify exact source joint counts and identity skinning palettes for their
nonidentity bind hierarchies. GPU startup also rejects mesh indices outside the
bound skeleton, with full rollback.

The GPU palette now supports 64 joints; GLSL and packaged SPIR-V agree. The RHI
inline uniform capacity is 4352 bytes, with a compile-time bound for the skinning
uniform structure. This increases command storage; R17 must measure the budget.

Validation: compliance 0 violations; Ninja Debug succeeded; full CTest passed
366 suites, 996 cases, 629190 assertions; git diff --check passed. Allocation-failure
sweeps reach successful completion after all preceding failures are checked.
Native evidence: [source rig frame](../screenshots/fps_r06_source_rig.png).
Hashes and capture context: [manifest](fps_source_rig_evidence.json).

This frame demonstrates source mesh rendering and the relaxed NPC arm pose.
It does not close R06 motion acceptance, crawler pose or R07 weapon-specific reload
grips. HUD overlap and oversized tracer remain open in R11/R13.

Self-audit: explicit ownership, no new frame allocation, strict source weight and
joint limits, source staging failure exercised, generic collision/animation/math
reused, shader/source agreement checked and all source/test registrations retained.

Motion review follow-up: source UV seams contained differing bone weights at the
same positions. The seam invariant fails when native-weight seam repair is disabled in the cook.
Native weights now take priority over retargeting. Authored attack poses aim source
bone directions forward instead of twisting upper arms backward. Updated source
provenance records retarget/weld counts and all authoring/tool hashes.
Native seam repair fault injection fails 1509 assertions; the repaired assets pass.
Two complete source cooks after direction-order normalization have identical hashes.
