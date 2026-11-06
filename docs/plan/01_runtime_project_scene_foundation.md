# Runtime Project and Scene Foundation

## 1. Overview and Scope

Phase A consolidates the engine project model, virtual file system, dynamic module ABI, and scene serialization pipeline under a single canonical architecture.

## 2. Canonical Project Manifest Schema v3

The project manifest schema is strictly unified between engine C runtime and editor C# host projection.

```json
{
  "SchemaVersion": 3,
  "ProjectId": "hospital_fps",
  "ProjectName": "HospitalFPS",
  "GameVersion": "0.1.0",
  "RequiredEngineVersion": "0.1.0",
  "GameModule": "example_fps",
  "GameModuleAbi": 3,
  "DefaultLocale": "tr-TR",
  "FallbackLocale": "en-US",
  "TargetFps": 60,
  "Window": {
    "Width": 1280,
    "Height": 720,
    "Fullscreen": false
  },
  "StartScene": "@scenes://hospital_main.scene",
  "VfsRoot": "data",
  "SaveSchemaVersion": 1
}
```

Rules:
- SchemaVersion is mandatory.
- Missing or unknown mandatory fields abort manifest loading.
- Unknown optional fields are preserved during round-trip operations.
- Migration follows the v1 to v2 to v3 progression chain.
- C# layer acts solely as a host ABI projection with zero authoritative schema divergence.
- Engine version, module ABI, and save schema version are validated independently.

## 3. Project-Rooted Virtual File System

The engine runtime entrypoint contract is:

```text
engine_app --project <absolute-project-root> [--scene <vfs-uri>]
```

Standard project mount table:
- `@config://` maps to `<project>/data/configs`
- `@assets://` maps to `<project>/data/assets`
- `@locales://` maps to `<project>/data/locales`
- `@scenes://` maps to `<project>/data/scenes`
- `@shaders://` maps to `<project>/data/shaders`
- `@user://` maps to platform user storage directory
- `@engine://` maps to read-only shared engine assets

Rules:
- Game modules never receive raw OS filesystem paths.
- Project mounts never silently shadow engine internal mounts.
- Path traversal sequences are rejected via EngineResult errors.
- Editor, standalone, test runners, and benchmarks share the exact mount builder.

## 4. Game Module Dynamic ABI v3

Dynamic library loading enforces strict versioning and capability negotiation.

```c
typedef struct EngineGameModuleDescriptor {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    const char *module_id;
    const char *game_version;
    const char *required_engine_version;
    uint64_t required_capabilities;
} EngineGameModuleDescriptor;
```

Full lifecycle sequence:
1. `query`
2. `create`
3. `initialize`
4. `load_scene`
5. `handle_event`
6. `fixed_update`
7. `render_extract`
8. `render`
9. `resize`
10. `focus_changed`
11. `save_state`
12. `load_state`
13. `query_capability`
14. `shutdown`
15. `destroy`

Rules:
- ABI major mismatch halts module loading immediately.
- ABI minor extension is validated using struct_size boundary checks.
- Module instance shutdown and destroy are guaranteed before DLL unload.
- Single runtime authority resides exclusively in EngineGameRuntime.

## 5. Canonical Scene Serialization and Migration

Scene header structure:

```json
{
  "SchemaVersion": 3,
  "SceneId": "hospital_main",
  "Entities": []
}
```

Components:
- `SceneMigrationRegistry`: Version transformation chain.
- `SceneValidationReport`: Structural integrity diagnostics.
- `SceneOpaqueComponentStore`: Preserves unmapped component JSON blocks.
- `SceneJsonWriter`: Formats deterministic output.
- `SceneLoadOptions` and `SceneSaveOptions`: Strict or partial error modes.

Rules:
- Component IDs resolve via reflection registry.
- Entity IDs remain stable across save and load cycles.
- Hierarchy parent handles resolve during a second pass.
- Missing parents fall back to root node with validation warnings.
- Writes to disk execute via temporary file and atomic rename.

## 6. Acceptance Criteria

- FPS and Dungeon modules load deterministically via manifest.
- Engine build contains zero game-specific symbols.
- Legacy manifests and scenes migrate without data loss.
- Standalone and editor produce matching scene state hashes.
- Unknown component round-trip test passes.
- Synthetic OOM during serialization creates no corrupted files.
