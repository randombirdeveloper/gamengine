# R06 navigation runtime substep

Status: partial R06 implementation; animation/content acceptance remains open.

The nearest-door heuristic is replaced by bounded A* over room centers, passable
door portals and clearance-offset furniture corners. Shared-room membership limits
edges; the existing swept collision resolver verifies each candidate segment.
No-path has zero waypoints and stops CHASE movement rather than selecting door0.
Positive and negative queries are cached until revision, target or stuck thresholds
invalidate them. Scratch storage is bounded stack data; no heap allocation occurs.

Seven required navigation settings now load from fps_level.cfg with schema bounds.
The existing low-level hospital initializer retains its deterministic initial
profile; native module startup replaces it with validated external level settings.
The waypoint bound is increased to 32 to accommodate multi-room furniture routes.

The regression was run against pre-change navigation/world source: all doors were
closed, yet the runtime reported a path and moved the chasing NPC. Both assertions
failed. After repair, the runtime stops with no damage. Further cases cover a closed
shortcut with an alternative connected route, furniture detours, prop removal with
revision change, missing/out-of-range settings and nonfinite input.

Legacy tests previously asserted a path through closed doors or toward a target
outside the room graph. They now assert no-path and revision refresh; the production
layout fixture separately verifies reachable routes. Test coverage was preserved.

Commands: cmake --preset ninja-debug; Ninja Debug; full CTest; compliance;
git diff --check. All passed: 366 suites, 991 cases, 619191 assertions; compliance 0 violations.

Self-audit: single graph search implementation; existing collision authority reused;
bounded nodes/waypoints; finite input guards; no owned pointers in snapshots; no
allocation or new SDL dependency. New source/test pairs and registrations are explicit.
Search cost and scheduling under dense combat still require R17 measurement.

Agent/budget follow-up: swept graph edges and corner offsets use each agent radius.
A narrow furniture gap accepts the smaller agent and rejects Tank. Required integer
path_queries_per_tick bounds new searches; cached answers cost no query. Round-robin
priority serves pending actors without starvation. Zero/invalid budgets fail schema
validation. Old graph code fails the radius case; old simulation fails five fairness
assertions plus invalid-budget handling. Native workload performance remains R17.
Final follow-up gate: 369 suites, 1004 cases, 642864 assertions; compliance 0.
