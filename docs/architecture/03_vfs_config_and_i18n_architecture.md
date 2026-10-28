# Architecture 03: Virtual File System (VFS), Config Schema Engine & Multi-Language `i18n`

## 1. Zero-Hardcoding Triad

Hardcoded paths, hardcoded numbers, and hardcoded language text are structurally impossible when every subsystem boots atop the **VFS -> Config -> `i18n` Triad**.

```mermaid
flowchart LR
    CLI["Bootstrap Mount Descriptor"] --> VFS["VfsContext (@config, @locales, @assets, @shaders, @user)"]
    VFS --> CFG["ConfigStore (Schema-Validated Key/Value Trees)"]
    VFS --> I18N["I18nContext (UTF-8 Catalogs, Fallback, Plural, Interpolation)"]
    CFG --> SUB["All Engine Subsystems (Renderer, Audio, Input, Physics, ECS, UI)"]
    I18N --> SUB
```

---

## 2. Virtual File System (`src/vfs/`)

### Logical Mount Point Architecture

Instead of OS paths (`"assets/textures/hero.png"` or `"C:\\game\\saves\\slot1.sav"`), subsystems address virtual URIs formed from `#define` mount scheme constants and manifest-derived keys:

- `@config://` — Read-only engine and gameplay configuration files.
- `@locales://` — Read-only localization catalogs and font glyph maps.
- `@assets://` — Read-only compiled textures, sprite atlases, tilemaps, audio, and 3D meshes.
- `@shaders://` — Read-only compiled GPU shader binaries (`SPIR-V`, `DXIL`, `MSL`) and pipeline reflection metadata.
- `@scenes://` — Read-only declarative scene hierarchy descriptions.
- `@user://` — Read/write sandboxed user preferences, runtime key-rebinding overrides, and save slots (mapped via SDL3 `SDL_GetPrefPath` inside `platform/backend_sdl3`).

### Security & Backend Polymorphism (`VfsBackendVTable`)

1. **Path Normalization & Traversal Guard (`vfs_path.c`)**: Rejects raw drive prefixes, backslashes, null-byte injections, and `".."` parent-directory escapes with `ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED`.
2. **Backend Implementations**:
   - `vfs_backend_os.c`: Maps logical mounts to host filesystem directories during development.
   - `vfs_backend_archive.c`: Reads packed binary `.pak` archives with `O(1)` hash-indexed offsets for shipping builds.
   - `vfs_backend_mock.c`: Pure in-memory virtual files populated inside unit tests—enabling 100% deterministic I/O failure simulation without touching disk!
3. **Layered Overlay Priority**: Multiple backends can mount onto the same alias by priority (e.g., `@user://input_overrides.cfg` overlays `@config://input_bindings.cfg`).

---

## 3. Schema-Validated Configuration Engine (`src/config/`)

### Declarative Structured Format

Configuration files use a clean, human-readable, deterministic `section.key = typed_value` format parsed by a zero-dependency state-machine lexer/parser (`config_lexer.c` + `config_parser.c`) into interned `StringId` keys inside `ConfigStore`:

- Supported Value Types: `bool`, `int64`, `float64`, `StringView`, `Vec2`, `Vec3`, `Vec4`, and homogeneous arrays `[v1, v2, ...]`.

### Mandatory Schema Validation (`config_schema.c`)

Before any subsystem reads `ConfigStore`, it validates its section against a `ConfigFieldSchema` descriptor array:

`src/config/config_schema.h`:

```c
#ifndef CONFIG_CONFIG_SCHEMA_H
#define CONFIG_CONFIG_SCHEMA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "core/string_view.h"

typedef enum ConfigValueType {
    CONFIG_VALUE_TYPE_BOOL = 1,
    CONFIG_VALUE_TYPE_INT64 = 2,
    CONFIG_VALUE_TYPE_FLOAT64 = 3,
    CONFIG_VALUE_TYPE_STRING = 4,
    CONFIG_VALUE_TYPE_VEC3 = 5
} ConfigValueType;

typedef struct ConfigFieldSchema {
    const char *key_path;
    ConfigValueType expected_type;
    bool is_required;
    double min_numeric_bound;
    double max_numeric_bound;
} ConfigFieldSchema;

typedef struct ConfigStore ConfigStore;

EngineResult config_schema_validate_section(
    const ConfigStore *store,
    const ConfigFieldSchema *fields,
    size_t field_count);

#endif
```

- Missing required keys or out-of-range numeric values fail immediately with exact diagnostic key IDs—eliminating silent hardcoded fallback bugs.
- `ConfigWatcher` supports live hot-reloading during development, notifying subscribed subsystems via typed `ConfigReloadCallback` structs.

---

## 4. Multi-Language `i18n` & `l10n` Subsystem (`src/i18n/`)

### Core Capabilities

1. **StringId Hash Lookup (`O(1)`)**: Locale keys defined in `*_locale_defs.h` (such as `UI_LOCALE_KEY_MENU_START`) are interned once into `StringId` handles and resolved in `O(1)` time from the active `I18nCatalog`.
2. **Locale Fallback Chain**: `I18nContext` maintains an active locale (e.g., `tr-TR`) plus an ordered fallback chain (e.g., `en-US`) configured in `@locales://locale_manifest.cfg`. Missing keys in a regional dialect resolve cleanly from the fallback catalog while incrementing `missing_translation_count` in telemetry.
3. **Grammar-Independent Named Token Interpolation (`i18n_formatter.c`)**:
   - Templates embed `{token_name}` placeholders so translators can reorder nouns, verbs, and numbers freely across SVO (English) and SOV/agglutinative (Turkish) sentence structures without altering C code.
4. **CLDR-Compatible Plural Rule Categories (`i18n_plural.c`)**:
   - Each locale manifest declares its plural rule selector (`PLURAL_RULE_ONE_OTHER`, `PLURAL_RULE_TURKISH_INVARIANT`, `PLURAL_RULE_SLAVIC`, `PLURAL_RULE_ARABIC`), selecting `.zero`, `.one`, `.few`, `.many`, or `.other` key variants automatically from an integer count parameter.
5. **Strict UTF-8 Codepoint Engine (`i18n_utf8.c`)**:
   - Full RFC-3629 UTF-8 decoder/validator feeding the `ui_text_shaper` glyph layout pass so multi-byte characters (`Ğ`, `ğ`, `Ü`, `ü`, `Ş`, `ş`, `İ`, `ı`, `Ö`, `ö`, `Ç`, `ç`, CJK, Cyrillic, symbols) render, wrap, and measure accurately by Unicode codepoints rather than raw `char` byte indices.
6. **Zero-Restart Hot Locale Switching**:
   - Calling `i18n_set_active_locale(i18n_ctx, target_locale_code)` increments a `locale_generation_counter`. UI widgets cache only their `StringId` key and parameter bindings, re-shaping text automatically on the next frame whenever `locale_generation_counter` changes!
