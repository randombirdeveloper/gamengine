---
name: config-vfs-i18n-pipeline
description: >-
  Mandatory workflow for adding tunable engine/gameplay values, virtual file paths, assets,
  or user-facing localized text so zero numbers, file paths, or language strings are ever
  hardcoded in C17 source code.
---

# Config, VFS & Multi-Language `i18n` Pipeline Skill

Activate this skill whenever a feature needs a tunable parameter, reads/writes any file or asset, or outputs any human-readable text (UI labels, HUD counters, input prompts, debug overlays, or localized error descriptions).

---

## 1. Workflow A: Adding a Tunable Runtime Value (Zero Hardcoded Numbers)

Never invent magic numbers or hardcoded fallback constants in `.c` initialization logic.

1. **Declare Key & Schema Bounds in `<domain>/<module>_schema_defs.h`**:
   ```c
   #ifndef PHYSICS_WORLD_2D_SCHEMA_DEFS_H
   #define PHYSICS_WORLD_2D_SCHEMA_DEFS_H

   #define PHYSICS_CFG_KEY_VEL_ITERATIONS "physics_2d.solver_velocity_iterations"
   #define PHYSICS_CFG_MIN_VEL_ITERATIONS 1.0
   #define PHYSICS_CFG_MAX_VEL_ITERATIONS 64.0

   #endif
   ```
2. **Add Field to `ConfigFieldSchema` Table**:
   - Mark `is_required = true` with `[min_numeric_bound, max_numeric_bound]`.
3. **Add External Entry to `data/configs/<domain>.cfg`**:
   - Populate the authoritative runtime value in the external config file.
4. **Update Test Fixtures**:
   - Add valid and out-of-range test cases to `tests/<domain>/test_<module>.c` verifying `ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION` when missing or out of bounds.

---

## 2. Workflow B: Adding a File or Asset Access (Zero Hardcoded Paths)

Never pass OS paths (`"assets/..."`, `"../..."`) or call `<stdio.h>` `fopen`.

1. **Use Logical VFS Mount Schemes (`src/vfs/vfs_defs.h`)**:
   - `@config://`, `@locales://`, `@assets://`, `@shaders://`, `@scenes://`, `@user://`.
2. **Register Asset in External Manifest (`data/manifests/*.manifest`)**:
   - Map a logical asset identifier (e.g., `ui.font.primary_sdf`) to its VFS URI and loader type.
3. **Define Logical Asset Key Macro in `*_defs.h`**:
   - `#define UI_ASSET_KEY_PRIMARY_FONT "ui.font.primary_sdf"`
4. **Acquire Handle via `AssetRegistry`**:
   - Resolve `StringId` -> `AssetHandle` via `asset_registry_acquire_by_key(...)` and release symmetrically on teardown.

---

## 3. Workflow C: Adding User-Facing or Diagnostic Text (100% Multi-Language `i18n`)

Never embed English, Turkish, or any natural-language sentence in C source files.

1. **Define Semantic Locale Key Macro in `<domain>/<module>_locale_defs.h`**:
   ```c
   #ifndef UI_PAUSE_MENU_LOCALE_DEFS_H
   #define UI_PAUSE_MENU_LOCALE_DEFS_H

   #define UI_LOCALE_KEY_PAUSE_TITLE "ui.pause.title"
   #define UI_LOCALE_KEY_PAUSE_RESUME "ui.pause.button_resume"
   #define UI_LOCALE_KEY_PAUSE_LANGUAGE "ui.pause.button_switch_language"

   #endif
   ```
2. **Add Translations to ALL Supported Locale Catalogs (`data/locales/*.loc`)**:
   - Update `data/locales/en-US.loc` **AND** `data/locales/tr-TR.loc` simultaneously to maintain 100% locale key parity.
   - Use named `{param}` tokens rather than positional `%s`/`%d` formatters so Turkish and English grammar reorderings work cleanly without C code changes.
3. **Bind Key in UI / Presenter**:
   - Store the `StringId` of `UI_LOCALE_KEY_*` inside the widget or presenter struct and resolve UTF-8 text per frame (or on `locale_generation` change) via `i18n_get_text` / `i18n_format_text`.
4. **Verify Multi-Locale & UTF-8 Parity in Tests**:
   - Test rendering/formatting in both `en-US` and `tr-TR` (including multi-byte UTF-8 codepoints `ĞğÜüŞşİıÖöÇç`) and verify live runtime locale switching updates output immediately.
