# R07 Reload Repair Record

Status: paused at the user's request after the ledger and acquired-marker-clock substeps. R07 as a whole remains open.

Three regressions enter through the actual weapon inventory reload/update/fire APIs:

| Regression | Before repair | Repaired contract |
| :--- | :--- | :--- |
| Reserve overflow during Remove | Six assertions fail; reserve wraps and reload state advances | Typed numeric-overflow result, unchanged slot ledger and reload cursor |
| Cancel during Seat | Six assertions fail; magazine is already usable before Seat completes | No magazine/ammo until Seat completes; cancel preserves absence; firing blocked |
| Duplicate start | Three assertions fail; elapsed stage resets | Already-running start is idempotent and emits no new start audio |

`fps_reload_state_step` stages state, ammo and output effects in local POD values and publishes only on success.
Weapon update propagates the fallible reload result instead of ignoring it.
Remove emits a dropped-magazine flag only when a magazine was actually present, preventing an absent-magazine restart from inventing another old magazine.
Wrong weapon identity, zero capacity, over-capacity ammo and invalid state/stage/type combinations are rejected; source/fixture callers initialize the matching weapon explicitly.
Seat commits the conserved reserve-to-magazine transfer exactly once. Subsequent updates retain that ledger.

Observed red run: `engine_test_runner.exe --suite fps_weapon`, three failing cases / 15 failed assertions before repair.
Repaired focused run: three matching suites / 11 cases / 280 assertions pass.
Full Debug: 369 suites / 1007 cases / 642907 assertions pass; compliance zero, Ninja warnings/errors zero.
The eight-question code review and local POD bounds/overflow/lifetime review found no allocation or retained-pointer ownership in this substep.

## Acquired marker clock

`fps_reload_timeline` acquires the production magazine and tube clips through AssetRegistry/VFS, validates required unique ordered markers, and copies immutable POD intervals before releasing the registry.
Missing, duplicate, nonfinite, unordered and invalid-duration markers fail loading; output timelines are published only after both clips succeed. OOM sweeps verify rollback and zero leaked bytes.
Reload initialization requires an explicit valid timeline; the old header stage-duration constants were removed. Test fixtures inject explicit timelines instead of runtime fallbacks.
The magazine clip now authors Lower, Remove, Withdrawn, Insert, Seat, Chamber and Ready markers; the new tube clip authors Lower, InsertShell and Ready with a visible hand motion.
Both clips are baked through the 49-bone source rig. A second source cook produced identical hashes for all 18 skeletal binaries (four model files and 14 clips).

Weapon updates own the reload cursor; viewmodel time mirrors it. Magazine pose samples that cursor directly; tube pose maps the current shell-loop cursor to the acquired tube clip.
Ammo transfer remains at Seat completion, with one shell per InsertShell transition. Tactical and empty paths retain separate chamber policies.
This substep uses one magazine animation profile for AK/P90/Glock; weapon-specific grips/part trajectories remain open.
The legacy weapon `reload_seconds` config field is still parsed for compatibility but no longer drives reload timing; schema cleanup remains part of R07 completion.

Fault injection removing the renderer's authoritative reload cursor mapping produced two failed palette assertions (magazine and tube); restoring it passes the actual character-presentation entry test.
The inventory regression also verifies that reload stays active past the former Lower-only viewmodel duration and that both cursors match.
[Native GPU snapshot](../screenshots/fps_r07_marker_timeline.png) at tick 60 shows the hand reload pose and absent-magazine HUD state; [build/config/hash record](fps_r07_marker_timeline.json) binds it to the dirty source build.
This is a scripted snapshot, not detached-part or normal-runtime-video acceptance. The body magazine is not yet hidden by part visibility; stage audio is not yet dispatched.

Final full Debug: 370 suites / 1011 cases / 650500 assertions pass; compliance zero, Ninja warnings/errors zero, diff check clean.
The eight-question, allocation rollback and bounds/overflow/lifetime review is complete for the added timeline module and modified bindings.
Remaining R07 work: multi-marker feedback, authored weapon parts/grips, socket-based drops, bounded geometry collisions, legacy timing schema cleanup and normal runtime reload video.
