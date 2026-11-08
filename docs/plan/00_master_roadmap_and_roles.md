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
    MF --> MG["G. Horror Atmosphere, Gear and Building"]
    MG --> MH["H. HospitalFPS 14 Subsystems and Build Wall Physics"]
    MH --> MI["I. Smoke Cloud 3D, Flashlight and RenderGraph"]
    MI --> MJ["J. 3D Spatial Audio, Occlusion and Mixer DSP"]
    MJ --> MK["K. Save v4 Persistence, Telemetry, Crash and Replay"]
    MK --> ML["L. Scene Schema v3, 3D Physics OBB/Capsule and Script Bridge"]
    ML --> MM["M. Dungeon Crawler 7 Subsystems and GPU Renderer"]
    MM --> MN["N. WPF Studio Editor, Host ABI v2 and Compliance Gate"]
    MN --> MO["O. Multi-Worker JobSystem and SPIR-V Shader Verification"]
    MO --> MP["P. Gurney Mobility, Hiding and Player Energy"]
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
| M7 | Phase G: Horror Atmosphere, Tactical Gear and Building (`07_horror_atmosphere_gear_and_building.md`) | M6 | Completed |
| M8 | Phase H: HospitalFPS 14 Subsystems, Missing Inputs and Build Wall Physics | M7 | Completed |
| M9 | Phase I: Smoke Cloud 3D Rendering, Tactical Flashlight and Core RenderGraph Activation | M8 | Completed |
| M10 | Phase J: 3D Spatial Audio, Acoustic Occlusion and Mixer DSP Evolution | M9 | Completed |
| M11 | Phase K: Save v4 Full State Persistence, Real-Time Telemetry, CrashContext and Replay | M10 | Completed |
| M12 | Phase L: Canonical Scene Schema v3 Reflection/Hierarchy, 3D Physics OBB/Capsule/BVH and Script-Blueprint Bridge | M11 | Completed |
| M13 | Phase M: Dungeon Crawler 7 Subsystems and GPU Renderer Integration | M12 | Completed |
| M14 | Phase N: WPF Studio Editor, Host ABI v2 Picking/Viewport/Runtime and Full Compliance Gate | M13 | Completed |
| M15 | Phase O: Multi-Worker JobSystem and Offline SPIR-V Shader Verification Pipeline | M14 | Completed |
| M16 | Phase P: Gurney Mobility, Barricades, Hiding, Acoustic Decoys and Player Energy (`08_gurney_mobility_and_energy.md`) | M15 | Core Implemented |

## 5. Definition of Done

Every phase and task must fulfill all criteria before merge:
- Zero compiler warnings under strict warning flags.
- Zero compliance auditor violations via verify_compliance.ps1.
- All unit, boundary, OOM, and integration test suites pass in CTest.
- Zero memory leaks detected across all execution branches.
- Physical line count per file remains strictly at or below 300 lines.
- Zero comments in source, scripts, headers, or markdown files.
- Atomic conventional git commit created upon verification.
