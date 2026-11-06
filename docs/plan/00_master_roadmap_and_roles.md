# Master Roadmap and Roles

## 1. Executive Summary

This master roadmap establishes single authority across the engine, editor, and game runtime. The target deliverable is a standalone, completable 20-30 minute HospitalFPS vertical slice on Windows x64 built with pure ISO C17, SDL3, and Ninja.

## 2. Dependency Graph

```mermaid
flowchart TD
    PA["Plan Cleanup"] --> MA["A. Runtime Project and Scene Foundation"]
    MA --> MB["B. WPF Editor Single Runtime"]
    MB --> MC["C. Packaging, Save and Reliability"]
    MC --> MD["D. HospitalFPS Vertical Slice"]
    MD --> ME["E. FPS Combat and AI Polish"]
    ME --> MF["F. Performance, Testing and Release"]
```

## 3. Engineering Roles and Responsibilities

- Role 1: Runtime and Foundation Architect
  - Owns project manifest schema v3, VFS project mounts, module ABI v3, and scene migration pipeline.
- Role 2: Host Interface and Editor Systems Engineer
  - Owns Host ABI v2, offscreen RHI viewport pipeline, undo and redo command synchronization.
- Role 3: Reliability and Packaging Specialist
  - Owns isolated staging packaging, slot-based versioned save and restore, minidump diagnostics, and replay determinism.
- Role 4: Gameplay and Encounter Designer
  - Owns room progression, objective state machines, encounter triggers, reinforcement waves, and tutorial facts.
- Role 5: Combat, AI and Audio Systems Engineer
  - Owns weapon tuning, physical object carrying, flash and grenade physics, perception queries, and audio attenuation.
- Role 6: QA, Performance and Release Gatekeeper
  - Owns 60 FPS frame telemetry budgets, CTest test suites, leak verification, and compliance gate validation.

## 4. Milestone Matrix and Status

| Milestone | Scope | Dependencies | Status |
| :--- | :--- | :--- | :--- |
| M0 | Plan Cleanup and Documentation Restructure | None | Completed |
| M1 | Phase A: Single Runtime and Project Foundation | M0 | Completed |
| M2 | Phase B: WPF Single Official Editor | M1 | Completed |
| M3 | Phase C: Packaging, Save and Crash Reliability | M2 | Completed |
| M4 | Phase D: HospitalFPS Vertical Slice Flow | M3 | Completed |
| M5 | Phase E: Combat, AI and Presentation Polish | M4 | Completed |
| M6 | Phase F: Performance, Testing and Release | M5 | Completed |
| M7 | Phase G: Horror Atmosphere, Tactical Gear and Building (`07_horror_atmosphere_gear_and_building.md`) | M6 | In Progress |

## 5. Definition of Done

Every phase and task must fulfill all criteria before merge:
- Zero compiler warnings under strict warning flags.
- Zero compliance auditor violations via verify_compliance.ps1.
- All unit, boundary, OOM, and integration test suites pass in CTest.
- Zero memory leaks detected across all execution branches.
- Physical line count per file remains strictly at or below 300 lines.
- Zero comments in source, scripts, headers, or markdown files.
- Atomic conventional git commit created upon verification.
