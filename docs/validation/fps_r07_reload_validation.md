# R07 Reload Repair Record

Status: in progress. This first substep repairs ledger safety; clip-marker timing, visible detached parts and stage audio remain open.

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

Remaining R07 work: acquired clip-marker timeline, one shared pose/gameplay clock, multi-marker feedback, authored weapon parts/grips, socket-based drops, bounded geometry collisions and normal runtime reload video.
