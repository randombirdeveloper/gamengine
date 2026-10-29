# Game Engine Master Documentation Index

## 1. Purpose of This Repository Blueprint

This documentation suite specifies the complete ruleset, architectural design, operational agent skills, automated compliance enforcement, and responsibility-separated implementation roadmap for a modular, data-driven **C17 + SDL3 + Ninja Game Engine**.

The engine launches as a **high-performance 2D game engine** while maintaining a **100% dimension-agnostic core** (`Vec3`/`Mat4` spatial math, `Orthographic` + `Perspective` camera matrices, `SDL_GPU` Render Hardware Interface, Sparse-Set ECS, `Ray3` unprojection, `Vec3` spatial audio, Virtual File System, external configuration schemas, and full multi-language `i18n` localization) so **3D rendering, meshes, lighting, and 3D physics** attach seamlessly without rewriting a single core module.

Every file in this repository obeys the engine's own structural discipline: **modular single-responsibility files (`<= 300` lines each), strict DRY organization, and zero inline comments**.

---

## 2. Constitutional Rules (`AGENT.md` & `docs/rules/`)

All human and AI contributors are bound by the root constitution and its six domain rule modules:

- **Root Constitution**: [`AGENT.md`](../AGENT.md) (Auto-discovered via [`AGENTS.md`](../AGENTS.md))
- **Project Memory Bank**: [`PROJECT_MEMORY.md`](../PROJECT_MEMORY.md)
- **Rule Module 01 — Code Hygiene, Zero Comments, 300-Line Cap & DRY**: [`docs/rules/01_code_hygiene_and_limits.md`](./rules/01_code_hygiene_and_limits.md)
- **Rule Module 02 — Constants, External Config, VFS Paths & Multi-Language `i18n`**: [`docs/rules/02_constants_config_and_i18n.md`](./rules/02_constants_config_and_i18n.md)
- **Rule Module 03 — Modularity, 1:1 `.h`/`.c` Pairing, Structs & Zero Global State**: [`docs/rules/03_modularity_headers_and_structs.md`](./rules/03_modularity_headers_and_structs.md)
- **Rule Module 04 — Memory Allocators, Frame Arenas, Error Handling & Safe C17**: [`docs/rules/04_memory_safety_and_c_standards.md`](./rules/04_memory_safety_and_c_standards.md)
- **Rule Module 05 — 2D-to-3D Agnosticism, SDL3 Encapsulation & Ninja Build**: [`docs/rules/05_dimension_agnostic_sdl3_and_ninja.md`](./rules/05_dimension_agnostic_sdl3_and_ninja.md)
- **Rule Module 06 — Exhaustive Testing, Headless Mocks & Unbreakable Gates**: [`docs/rules/06_testing_and_enforcement_gates.md`](./rules/06_testing_and_enforcement_gates.md)

---

## 3. Engine Architecture Specifications (`docs/architecture/`)

Deep engineering blueprints covering directory structure, C data structures, vtable interfaces, data schemas, and the 2D-to-3D expansion bridge:

1. **System Overview, Directory Topology & Layer Dependency DAG**: [`docs/architecture/01_engine_overview_and_directory_tree.md`](./architecture/01_engine_overview_and_directory_tree.md)
2. **Memory Domains, Custom Allocators, Generation Handles & Core Containers**: [`docs/architecture/02_memory_handles_and_core_types.md`](./architecture/02_memory_handles_and_core_types.md)
3. **Virtual File System (VFS), Schema Config Engine & Multi-Language `i18n`**: [`docs/architecture/03_vfs_config_and_i18n_architecture.md`](./architecture/03_vfs_config_and_i18n_architecture.md)
4. **Unified Spatial Math (`Vec3`/`Mat4`), Unified Camera & 2D-on-3D Bridge**: [`docs/architecture/04_unified_math_and_2d_3d_bridge.md`](./architecture/04_unified_math_and_2d_3d_bridge.md)
5. **Data-Oriented Sparse-Set ECS, System Scheduler & Scene Serialization**: [`docs/architecture/05_ecs_and_scene_serialization.md`](./architecture/05_ecs_and_scene_serialization.md)
6. **Render Hardware Interface (`RhiDevice`), `SDL_GPU` Backend & 2D/3D Render Passes**: [`docs/architecture/06_rhi_sdl3_gpu_and_render_passes.md`](./architecture/06_rhi_sdl3_gpu_and_render_passes.md)
7. **Action-Mapped Input, Spatial Audio, 2D/3D Physics Seam & Asset Pipeline**: [`docs/architecture/07_input_audio_physics_and_assets.md`](./architecture/07_input_audio_physics_and_assets.md)
8. **CMake + Ninja Build Architecture, Headless Mocks & Test Framework**: [`docs/architecture/08_build_system_ninja_and_testing.md`](./architecture/08_build_system_ninja_and_testing.md)

---

## 4. External Data Schemas & Engineering Cookbooks (`docs/schemas/` & `docs/standards/`)

### Formal External File Formats (Zero Hardcoding Specifications)

- **Schema 01 — VFS Mounts & `.cfg` Configuration Grammar**: [`docs/schemas/01_config_and_vfs_mount_format.md`](./schemas/01_config_and_vfs_mount_format.md)
- **Schema 02 — Multi-Language `i18n` Catalogs (`en-US` / `tr-TR`), Plurals & UTF-8 Ranges**: [`docs/schemas/02_i18n_locale_and_plural_format.md`](./schemas/02_i18n_locale_and_plural_format.md)
- **Schema 03 — Asset Manifests & Dimension-Agnostic 2D/3D `.scene` Format**: [`docs/schemas/03_asset_manifest_and_scene_format.md`](./schemas/03_asset_manifest_and_scene_format.md)
- **Schema 04 — `SDL_GPU` Shader Manifests, Uniform Slots & 2D/3D Vertex Layouts**: [`docs/schemas/04_shader_and_material_contract.md`](./schemas/04_shader_and_material_contract.md)

### Implementation Standards & Multi-Agent Governance

- **Standard 01 — C17 Cleanup Idioms, Table-Driven DRY & OOM Sweep Pattern**: [`docs/standards/01_c17_idioms_and_error_cleanup.md`](./standards/01_c17_idioms_and_error_cleanup.md)
- **Standard 02 — CMake + Ninja Presets, Warning Flags & `PRIVATE` SDL3 Isolation**: [`docs/standards/02_cmake_ninja_and_sdl3_blueprint.md`](./standards/02_cmake_ninja_and_sdl3_blueprint.md)
- **Standard 03 — Multi-Agent Role Handoff & Parallel Execution Protocol**: [`docs/standards/03_subagent_and_role_handoff_protocol.md`](./standards/03_subagent_and_role_handoff_protocol.md)

---

## 5. Responsibility-Separated Execution Plan & Tasklists (`docs/plan/`)

The complete project execution plan is strictly separated from `AGENT.md` and organized into **eight distinct engineering roles** across **eight sequential phases**:

- **Master Roadmap, Role Matrix (RACI) & Definition of Done**: [`docs/plan/00_master_roadmap_and_roles.md`](./plan/00_master_roadmap_and_roles.md)
- **Phase 1 — Toolchain, Ninja Build, Test Runner, Memory & Core Containers**: [`docs/plan/01_phase1_foundation_build_and_memory.md`](./plan/01_phase1_foundation_build_and_memory.md)
- **Phase 2 — Virtual File System, External Config Schema & Multi-Language `i18n`**: [`docs/plan/02_phase2_vfs_config_and_i18n.md`](./plan/02_phase2_vfs_config_and_i18n.md)
- **Phase 3 — SDL3 Platform, Deterministic Clock, Action Input & Spatial Audio**: [`docs/plan/03_phase3_platform_sdl3_input_and_audio.md`](./plan/03_phase3_platform_sdl3_input_and_audio.md)
- **Phase 4 — Unified 2D/3D Math, Sparse-Set ECS, Scene Serializer & Asset Pipeline**: [`docs/plan/04_phase4_math_ecs_and_assets.md`](./plan/04_phase4_math_ecs_and_assets.md)
- **Phase 5 — Render Hardware Interface (`SDL_GPU` + `MockRHI`), Shaders & Camera**: [`docs/plan/05_phase5_rhi_and_unified_render_core.md`](./plan/05_phase5_rhi_and_unified_render_core.md)
- **Phase 6 — 2D Render Passes (Sprites, Tilemaps, Localized UI) & 2D Physics**: [`docs/plan/06_phase6_2d_engine_systems_and_physics.md`](./plan/06_phase6_2d_engine_systems_and_physics.md)
- **Phase 7 — Determinism Replay, Telemetry, Stress/OOM Audits & 2D Vertical Slice**: [`docs/plan/07_phase7_tools_qa_and_2d_vertical_slice.md`](./plan/07_phase7_tools_qa_and_2d_vertical_slice.md)
- **Phase 8 — Zero-Refactor 3D Expansion Plan (Meshes, Perspective, Lighting, 3D Physics)**: [`docs/plan/08_phase8_3d_expansion_architecture_plan.md`](./plan/08_phase8_3d_expansion_architecture_plan.md)

---

## 6. Agent Skills & Mechanical Enforcement (`.agents/`)

Operational workflows and automated rule-enforcement hooks:

- **Module Scaffolding Skill**: [`.agents/skills/engine-module-scaffold/SKILL.md`](../.agents/skills/engine-module-scaffold/SKILL.md)
- **Rule Compliance Auditor Skill**: [`.agents/skills/rule-compliance-auditor/SKILL.md`](../.agents/skills/rule-compliance-auditor/SKILL.md)
  - Executable Verifier: [`.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`](../.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1)
- **SDL3 + Ninja Build & Test Skill**: [`.agents/skills/sdl3-ninja-build-and-test/SKILL.md`](../.agents/skills/sdl3-ninja-build-and-test/SKILL.md)
- **Dimension-Agnostic Renderer & ECS Skill**: [`.agents/skills/dimension-agnostic-renderer-ecs/SKILL.md`](../.agents/skills/dimension-agnostic-renderer-ecs/SKILL.md)
- **Config, VFS & `i18n` Pipeline Skill**: [`.agents/skills/config-vfs-i18n-pipeline/SKILL.md`](../.agents/skills/config-vfs-i18n-pipeline/SKILL.md)
- **Automated Turn-Completion Enforcement Hook**: [`.agents/hooks.json`](../.agents/hooks.json) invoking [`.agents/scripts/stop_compliance_gate.ps1`](../.agents/scripts/stop_compliance_gate.ps1)

---

## 7. Recommended Reading Order for AI Agents

```mermaid
flowchart LR
    A["1. AGENT.md"] --> B["2. docs/rules/01..06"]
    B --> C["3. Relevant docs/architecture/ spec"]
    C --> D["4. Assigned task in docs/plan/"]
    D --> E["5. Activate .agents/skills/ workflow"]
    E --> F["6. Run verify_compliance.ps1 + ninja + ctest"]
```
